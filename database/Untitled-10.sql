ALTER USER 'root'@'localhost' ACCOUNT UNLOCK;

CREATE USER IF NOT EXISTS 'stp_app'@'localhost' IDENTIFIED BY 'SmartTravel@2026';
CREATE USER IF NOT EXISTS 'stp_app'@'127.0.0.1' IDENTIFIED BY 'SmartTravel@2026';
GRANT ALL PRIVILEGES ON smart_travel_planner.* TO 'stp_app'@'localhost';
GRANT ALL PRIVILEGES ON smart_travel_planner.* TO 'stp_app'@'127.0.0.1';
FLUSH PRIVILEGES;