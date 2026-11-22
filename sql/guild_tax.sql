CREATE TABLE IF NOT EXISTS guild_tax_attempt (
    event_id CHAR(32) CHARACTER SET ascii COLLATE ascii_bin PRIMARY KEY,
    created_at TIMESTAMP(6) NOT NULL DEFAULT CURRENT_TIMESTAMP(6),
    guild_id INT UNSIGNED NOT NULL,
    character_guid INT UNSIGNED NOT NULL,
    character_name VARCHAR(48) NOT NULL,
    rate TINYINT UNSIGNED NOT NULL,
    gross INT UNSIGNED NOT NULL,
    tax INT UNSIGNED NOT NULL,
    net INT UNSIGNED NOT NULL,
    source_guid BIGINT UNSIGNED NOT NULL,
    source_entry INT UNSIGNED NOT NULL,
    reported_failure BOOLEAN NOT NULL DEFAULT FALSE,
    KEY guild_time (guild_id, created_at),
    KEY guild_character_time (guild_id, character_guid, created_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS guild_tax_deposit (
    event_id CHAR(32) CHARACTER SET ascii COLLATE ascii_bin PRIMARY KEY,
    wallet_debit BIGINT NOT NULL,
    bank_credit BIGINT UNSIGNED NOT NULL
) ENGINE=InnoDB;
