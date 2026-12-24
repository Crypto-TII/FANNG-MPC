-- For a database made before stored offline material (Player.x -mode offline). Run it once.
-- New databases get these tables from schema-gc.sql and schema-io.sql.
ALTER TABLE share
    ENGINE = InnoDB,
    ADD INDEX share_slot (PLAYER, CHANNEL, ID);

ALTER TABLE authenticated_material
    ENGINE = InnoDB,
    ADD COLUMN BATCH  VARCHAR(64) NOT NULL DEFAULT '',
    ADD COLUMN PART   INTEGER     NOT NULL DEFAULT 0,
    ADD COLUMN THREAD INTEGER     NOT NULL DEFAULT 0,
    ADD COLUMN BLOCK  BIGINT      NOT NULL DEFAULT 0,
    ADD COLUMN ITEMS  INTEGER     NOT NULL DEFAULT 1,
    ADD INDEX material_slot (BATCH, PLAYER, MATERIAL_TYPE, PART, THREAD, BLOCK);

CREATE TABLE material_batch
(
    BATCH                   VARCHAR(64)   NOT NULL,
    PLAYER                  INTEGER       NOT NULL,
    HEADER                  TEXT          NOT NULL,
    TAG                     CHAR(64)      NOT NULL,
    STATE                   VARCHAR(16)   NOT NULL,
    CREATION_DATE           TIMESTAMP     NOT NULL DEFAULT NOW(),
    PRIMARY KEY (BATCH, PLAYER)
) ENGINE = InnoDB;
