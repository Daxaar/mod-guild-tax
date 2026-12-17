# Guild Tax Burden

Automatically contributes a configured share of creature and chest coins to each opted-in guild. It rounds down to copper after group splitting and any loot restrictions. Bots and humans use the same path. The module ships disabled.

Apply sql/guild_tax.sql to the character database before enabling. Install guild_tax.conf from the template. Set GuildTax.Rates to comma-separated guild ID and whole percentage pairs. For example, `GuildTax.Rates = "5:10,12:6"` sets guild 5 to 10% and guild 12 to 6%. Unlisted guilds and zero rates are exempt. GuildTax.NotifyMinCopper sets the notification threshold. A value of zero disables notices.

The attempt row records gross, expected net and tax, historical guild and rate, and the loot source GUID and entry. The deposit evidence is written in the same transaction as the guild-bank balance, player balance, and native bank log. The Hub ranks only matching evidence. It flags over 5% known errors from 20 or more checked events over 24 hours, excluding the newest five minutes. Missing evidence without a reported failure is tracked separately. The reported copper delta applies only to persisted evidence.

Ordinary deposits keep their existing path. The tax path uses the existing in-memory balance and asynchronous save model. After an uncertain commit or abrupt shutdown the attempt or callback might be missing. The report detects persisted mismatches and logged failures but cannot inventory events for which both records were lost. No balances are corrected automatically.

Disable GuildTax.Enable to restore untaxed looting. A binary rollback requires the previous worldserver only. Leave the ledger in place so historical data remains available.

## Core compatibility

Choose the patch for your [Playerbot core](https://github.com/mod-playerbots/azerothcore-wotlk) revision. Apply only one. Both provide a per-recipient coin award hook and an optional audit path for guild-bank deposits.

| Core revision | Patch |
| --- | --- |
| `020e207d73eb` | [Current patch](patches/azerothcore-loot-audit.patch) |
| `be923cbc45c3` | [Previous patch](patches/azerothcore-loot-audit-be923cbc45c3.patch) |

From the core checkout, review the selected file, run `git apply --check <patch-path>`, then `git apply <patch-path>`. Place this repository under `modules/mod-guild-tax` before building the worldserver. Recheck the patch and test normal deposits, split loot, and disabled behavior when updating core.

[Journey Hub](https://github.com/Daxaar/acore-journey-hub) provides a read-only leaderboard and an optional authenticated rate editor.
