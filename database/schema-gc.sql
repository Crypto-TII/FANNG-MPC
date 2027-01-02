CREATE SCHEMA IF NOT EXISTS mcplib-database-test;

CREATE TABLE IF NOT EXISTS authenticated_material
(
    ID                      INTEGER       NOT NULL AUTO_INCREMENT,
    PLAYER                  INTEGER       NOT NULL,
    MATERIAL_TYPE           INTEGER       NOT NULL,
    MATERIAL                LONGTEXT      NOT NULL,
    CHOICEBITS              VARCHAR(256)  NOT NULL,
    USED                    bool          NOT NULL DEFAULT false,
    CREATION_DATE           TIMESTAMP     NOT NULL DEFAULT NOW(),
    BATCH                   VARCHAR(64)   NOT NULL DEFAULT '',
    PART                    INTEGER       NOT NULL DEFAULT 0,
    THREAD                  INTEGER       NOT NULL DEFAULT 0,
    BLOCK                   BIGINT        NOT NULL DEFAULT 0,
    ITEMS                   INTEGER       NOT NULL DEFAULT 1,
    CONSTRAINT material_id
        PRIMARY KEY (ID),
    INDEX material_slot (BATCH, PLAYER, MATERIAL_TYPE, PART, THREAD, BLOCK)
)ENGINE = InnoDB;

CREATE TABLE IF NOT EXISTS material_batch
(
    BATCH                   VARCHAR(64)   NOT NULL,
    PLAYER                  INTEGER       NOT NULL,
    HEADER                  TEXT          NOT NULL,
    TAG                     CHAR(64)      NOT NULL,
    STATE                   VARCHAR(16)   NOT NULL,
    CREATION_DATE           TIMESTAMP     NOT NULL DEFAULT NOW(),
    PRIMARY KEY (BATCH, PLAYER)
) ENGINE = InnoDB;

CREATE TABLE IF NOT EXISTS garbled_circuit
(
    ID                       INTEGER       NOT NULL AUTO_INCREMENT,
    PLAYER                   INTEGER       NOT NULL,
    CIRCUIT_NUMBER           INTEGER       NOT NULL,
    CIRCUIT_CONTENT          LONGTEXT      NOT NULL,
    CHOICEBITS               VARCHAR(256)  NOT NULL,
    USED                     bool          NOT NULL DEFAULT false,
    CREATION_DATE            TIMESTAMP     NOT NULL DEFAULT NOW(),
    CONSTRAINT circuit_id
        PRIMARY KEY (ID)
) ENGINE = MyISAM;