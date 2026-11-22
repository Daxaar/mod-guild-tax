#include "Chat.h"
#include "Config.h"
#include "CryptoRandom.h"
#include "DatabaseEnv.h"
#include "Guild.h"
#include "Log.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "StringFormat.h"
#include "Util.h"
#include "WorldSession.h"
#include <sstream>
#include <unordered_map>

namespace
{
std::unordered_map<uint32, uint32> rates;
uint32 noticeMinimum = 0;
bool enabled = false;

class GuildTaxWorld final : public WorldScript
{
public:
    GuildTaxWorld() : WorldScript("GuildTaxWorld") {}

    void OnAfterConfigLoad(bool reload) override
    {
        enabled = false;
        rates.clear();
        if (!sConfigMgr->GetOption<bool>("GuildTax.Enable", false))
            return;

        std::istringstream config(sConfigMgr->GetOption<std::string>("GuildTax.Rates", ""));
        std::string entry;
        while (std::getline(config, entry, ','))
        {
            std::istringstream item(entry);
            uint32 guild = 0, rate = 0;
            char colon = 0;
            if (!(item >> guild >> colon >> rate) || colon != ':' || !guild || rate > 100
                || !(item >> std::ws).eof() || !rates.emplace(guild, rate).second)
            {
                rates.clear();
                LOG_ERROR("module", "GuildTax disabled: invalid or duplicate guild rate '{}'", entry);
                return;
            }
        }

        noticeMinimum = sConfigMgr->GetOption<uint32>("GuildTax.NotifyMinCopper", 100);
        if (reload)
            OnStartup();
    }

    void OnStartup() override
    {
        enabled = false;
        if (rates.empty() || !sConfigMgr->GetOption<bool>("GuildTax.Enable", false))
            return;
        enabled = CharacterDatabase.Query("SHOW TABLES LIKE 'guild_tax_attempt'")
            && CharacterDatabase.Query("SHOW TABLES LIKE 'guild_tax_deposit'");
        if (!enabled)
            LOG_ERROR("module", "GuildTax disabled: run the character database migration before enabling it");
    }
};

class GuildTaxPlayer final : public PlayerScript
{
public:
    GuildTaxPlayer() : PlayerScript("GuildTaxPlayer", { PLAYERHOOK_ON_COIN_LOOT_AWARDED }) {}

    void OnPlayerCoinLootAwarded(Player* player, ObjectGuid source, uint32 entry, uint32 gross) override
    {
        if (!enabled)
            return;

        auto rate = rates.find(player->GetGuildId());
        if (rate == rates.end())
            return;

        uint32 const tax = uint64(gross) * rate->second / 100;
        if (!tax)
            return;

        auto* guild = player->GetGuild();
        auto* session = player->GetSession();
        std::string const id = ByteArrayToHexStr(Acore::Crypto::GetRandomBytes<16>());
        bool const canDeposit = guild && session && player->GetMoney() >= tax
            && guild->GetTotalBankMoney() <= GUILD_BANK_MONEY_LIMIT - tax;

        std::string const& playerName = player->GetName();
        std::string const name = Acore::Impl::ByteArrayToHexStr(
            reinterpret_cast<uint8 const*>(playerName.data()), playerName.size());
        auto const attempt = Acore::StringFormat(
            "INSERT INTO guild_tax_attempt "
            "(event_id,guild_id,character_guid,character_name,rate,gross,tax,net,source_guid,source_entry,reported_failure) "
            "VALUES ('{}',{},{},CONVERT(0x{} USING utf8mb4),{},{},{},{},{},{},",
            id, player->GetGuildId(), player->GetGUID().GetCounter(), name, rate->second, gross, tax,
            gross - tax, source.GetRawValue(), entry);
        CharacterDatabase.Execute("{}", attempt + (canDeposit ? "0)" : "1)"));
        if (!canDeposit)
        {
            LOG_WARN("module", "GuildTax {} skipped: guild bank or wallet cannot accept transfer", id);
            return;
        }

        guild->HandleMemberDepositMoney(session, tax,
            [session, character = player->GetGUID(), id, attempt, tax](CharacterDatabaseTransaction trans, int64 debit, uint64 credit)
            {
                if (!trans)
                {
                    CharacterDatabase.Execute("{}1) ON DUPLICATE KEY UPDATE reported_failure=1", attempt);
                    LOG_WARN("module", "GuildTax {} skipped: deposit was rejected", id);
                    return;
                }
                trans->Append("INSERT INTO guild_tax_deposit (event_id,wallet_debit,bank_credit) VALUES ('{}',{},{})",
                    id, debit, credit);
                session->AddTransactionCallback(CharacterDatabase.AsyncCommitTransaction(trans)).AfterComplete(
                    [session, character, id, attempt, tax, debit, credit](bool success)
                    {
                        if (!success)
                        {
                            CharacterDatabase.Execute("{}1) ON DUPLICATE KEY UPDATE reported_failure=1", attempt);
                            LOG_ERROR("module", "GuildTax {}: deposit transaction returned failure for {} copper", id, tax);
                            return;
                        }
                        if (debit != tax || credit != tax)
                        {
                            LOG_ERROR("module", "GuildTax {}: expected {} copper, wallet debit {}, bank credit {}",
                                id, tax, debit, credit);
                            return;
                        }
                        if (noticeMinimum && tax >= noticeMinimum && session->GetPlayer()
                            && session->GetPlayer()->GetGUID() == character)
                            ChatHandler(session).SendSysMessage(Acore::StringFormat("Guild tax: {}g {}s {}c",
                                tax / 10000, tax / 100 % 100, tax % 100));
                    });
            });
    }
};
}

void Addmod_guild_taxScripts()
{
    new GuildTaxWorld();
    new GuildTaxPlayer();
}
