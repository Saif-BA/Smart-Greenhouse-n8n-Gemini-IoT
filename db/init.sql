CREATE EXTENSION IF NOT EXISTS timescaledb;

CREATE TABLE IF NOT EXISTS serre_mesures (
    time TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    temperature DOUBLE PRECISION,
    humidite DOUBLE PRECISION,
    temp_exterieure DOUBLE PRECISION,
    humidite_exterieure DOUBLE PRECISION,
    etat_relais TEXT,
    decision_llm TEXT
);

SELECT create_hypertable('serre_mesures', 'time', if_not_exists => TRUE);
