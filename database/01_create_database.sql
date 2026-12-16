-- ============================================================================
-- File: 01_create_database.sql
-- Project: Smart Travel & Trip Planner
-- Description: Creates the smart_travel_planner MySQL 8.4 database with
--              utf8mb4 character set and sets it as the active schema.
-- Execution Order: 1 of 6
-- ============================================================================

DROP DATABASE IF EXISTS smart_travel_planner;

CREATE DATABASE smart_travel_planner
    CHARACTER SET utf8mb4
    COLLATE utf8mb4_unicode_ci;

USE smart_travel_planner;

-- Verify active database and MySQL version
SELECT DATABASE() AS active_database, VERSION() AS mysql_version;
