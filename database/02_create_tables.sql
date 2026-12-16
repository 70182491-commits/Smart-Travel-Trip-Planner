-- ============================================================================
-- File: 02_create_tables.sql
-- Project: Smart Travel & Trip Planner
-- Description: Creates all 11 normalized tables (3NF) with primary keys,
--              unique constraints, check constraints, and proper data types.
--              Foreign keys and secondary indexes are applied in
--              04_relationships_and_indexes.sql.
-- Execution Order: 2 of 6
-- ============================================================================

USE smart_travel_planner;

-- 1. Categories table
CREATE TABLE categories (
    category_id   INT AUTO_INCREMENT PRIMARY KEY,
    category_name VARCHAR(80)  NOT NULL,
    description   VARCHAR(255) NULL,
    icon_name     VARCHAR(50)  NOT NULL DEFAULT 'compass',
    created_at    TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP,
    CONSTRAINT uq_categories_name UNIQUE (category_name)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 2. Users table (Customers and Admin accounts)
CREATE TABLE users (
    user_id            INT AUTO_INCREMENT PRIMARY KEY,
    full_name          VARCHAR(100) NOT NULL,
    email              VARCHAR(150) NOT NULL,
    password_hash      VARCHAR(255) NOT NULL,
    role               ENUM('customer', 'admin') NOT NULL DEFAULT 'customer',
    phone              VARCHAR(30)  NULL,
    city               VARCHAR(80)  NULL,
    country            VARCHAR(80)  NULL,
    preferred_currency VARCHAR(10)  NOT NULL DEFAULT 'USD',
    bio                VARCHAR(500) NULL,
    is_active          TINYINT(1)   NOT NULL DEFAULT 1,
    created_at         TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at         TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    CONSTRAINT uq_users_email UNIQUE (email)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 3. Admins table (Admin role metadata linked 1-to-1 with users)
CREATE TABLE admins (
    admin_id     INT AUTO_INCREMENT PRIMARY KEY,
    user_id      INT NOT NULL,
    admin_title  VARCHAR(100) NOT NULL DEFAULT 'System Administrator',
    department   VARCHAR(100) NOT NULL DEFAULT 'Operations',
    access_level ENUM('super_admin', 'moderator', 'analyst') NOT NULL DEFAULT 'super_admin',
    assigned_at  TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP,
    CONSTRAINT uq_admins_user_id UNIQUE (user_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 4. Destinations table (Graph vertices and catalog items)
CREATE TABLE destinations (
    destination_id   INT AUTO_INCREMENT PRIMARY KEY,
    category_id      INT           NOT NULL,
    name             VARCHAR(120)  NOT NULL,
    country          VARCHAR(100)  NOT NULL,
    description      TEXT          NOT NULL,
    image_path       VARCHAR(255)  NOT NULL,
    rating           DECIMAL(3,2)  NOT NULL DEFAULT 4.50,
    estimated_budget DECIMAL(10,2) NOT NULL,
    popularity       INT           NOT NULL DEFAULT 0,
    available_slots  INT           NOT NULL DEFAULT 25,
    best_season      VARCHAR(100)  NULL,
    recommended_days INT           NOT NULL DEFAULT 5,
    is_active        TINYINT(1)    NOT NULL DEFAULT 1,
    created_at       TIMESTAMP     NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at       TIMESTAMP     NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    CONSTRAINT uq_destinations_name_country UNIQUE (name, country),
    CONSTRAINT chk_destinations_rating CHECK (rating >= 0.00 AND rating <= 5.00),
    CONSTRAINT chk_destinations_budget CHECK (estimated_budget >= 0.00),
    CONSTRAINT chk_destinations_popularity CHECK (popularity >= 0),
    CONSTRAINT chk_destinations_slots CHECK (available_slots >= 0),
    CONSTRAINT chk_destinations_days CHECK (recommended_days > 0)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 5. Favorites table (Customer saved destinations)
CREATE TABLE favorites (
    favorite_id    INT AUTO_INCREMENT PRIMARY KEY,
    user_id        INT NOT NULL,
    destination_id INT NOT NULL,
    created_at     TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    CONSTRAINT uq_favorites_user_dest UNIQUE (user_id, destination_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 6. Trips table (Planned customer trips and budget breakdowns)
CREATE TABLE trips (
    trip_id            INT AUTO_INCREMENT PRIMARY KEY,
    user_id            INT           NOT NULL,
    destination_id     INT           NOT NULL,
    trip_title         VARCHAR(150)  NOT NULL,
    departure_date     DATE          NOT NULL,
    return_date        DATE          NOT NULL,
    num_travelers      INT           NOT NULL DEFAULT 1,
    preferences        VARCHAR(255)  NULL,
    estimated_budget   DECIMAL(10,2) NOT NULL DEFAULT 0.00,
    transport_cost     DECIMAL(10,2) NOT NULL DEFAULT 0.00,
    accommodation_cost DECIMAL(10,2) NOT NULL DEFAULT 0.00,
    food_cost          DECIMAL(10,2) NOT NULL DEFAULT 0.00,
    activities_cost    DECIMAL(10,2) NOT NULL DEFAULT 0.00,
    other_cost         DECIMAL(10,2) NOT NULL DEFAULT 0.00,
    trip_status        ENUM('Planned', 'Upcoming', 'Completed', 'Cancelled') NOT NULL DEFAULT 'Planned',
    created_at         TIMESTAMP     NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at         TIMESTAMP     NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    CONSTRAINT chk_trips_dates CHECK (return_date >= departure_date),
    CONSTRAINT chk_trips_travelers CHECK (num_travelers > 0),
    CONSTRAINT chk_trips_costs CHECK (
        estimated_budget >= 0.00 AND
        transport_cost >= 0.00 AND
        accommodation_cost >= 0.00 AND
        food_cost >= 0.00 AND
        activities_cost >= 0.00 AND
        other_cost >= 0.00
    )
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 7. Bookings table (Academic booking simulator records)
CREATE TABLE bookings (
    booking_id           INT AUTO_INCREMENT PRIMARY KEY,
    booking_code         VARCHAR(32)   NOT NULL,
    user_id              INT           NOT NULL,
    trip_id              INT           NOT NULL,
    destination_id       INT           NOT NULL,
    travelers_count      INT           NOT NULL DEFAULT 1,
    total_estimated_cost DECIMAL(10,2) NOT NULL DEFAULT 0.00,
    booking_status       ENUM('Pending', 'Confirmed', 'Cancelled') NOT NULL DEFAULT 'Pending',
    queue_position       INT           NULL,
    special_requests     VARCHAR(500)  NULL,
    requested_at         TIMESTAMP     NOT NULL DEFAULT CURRENT_TIMESTAMP,
    processed_at         TIMESTAMP     NULL,
    cancelled_at         TIMESTAMP     NULL,
    CONSTRAINT uq_bookings_code UNIQUE (booking_code),
    CONSTRAINT chk_bookings_travelers CHECK (travelers_count > 0),
    CONSTRAINT chk_bookings_cost CHECK (total_estimated_cost >= 0.00)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 8. Travelers table (Individual traveler details per trip/booking)
CREATE TABLE travelers (
    traveler_id        INT AUTO_INCREMENT PRIMARY KEY,
    trip_id            INT          NOT NULL,
    booking_id         INT          NULL,
    full_name          VARCHAR(120) NOT NULL,
    age                INT          NOT NULL,
    passport_reference VARCHAR(50)  NULL,
    traveler_type      ENUM('Adult', 'Child', 'Senior') NOT NULL DEFAULT 'Adult',
    dietary_notes      VARCHAR(200) NULL,
    CONSTRAINT chk_travelers_age CHECK (age > 0 AND age <= 120)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 9. Itineraries table (Day-by-day trip schedule)
CREATE TABLE itineraries (
    itinerary_id         INT AUTO_INCREMENT PRIMARY KEY,
    trip_id              INT           NOT NULL,
    day_number           INT           NOT NULL,
    time_slot            VARCHAR(50)   NOT NULL DEFAULT 'Morning',
    activity_title       VARCHAR(150)  NOT NULL,
    activity_description TEXT          NULL,
    estimated_cost       DECIMAL(10,2) NOT NULL DEFAULT 0.00,
    CONSTRAINT chk_itineraries_day CHECK (day_number > 0),
    CONSTRAINT chk_itineraries_cost CHECK (estimated_cost >= 0.00),
    CONSTRAINT uq_itineraries_slot UNIQUE (trip_id, day_number, time_slot, activity_title)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 10. Travel Routes table (Weighted Graph edges between destinations)
CREATE TABLE travel_routes (
    route_id              INT AUTO_INCREMENT PRIMARY KEY,
    source_destination_id INT           NOT NULL,
    target_destination_id INT           NOT NULL,
    distance_km           DECIMAL(10,2) NOT NULL,
    estimated_cost        DECIMAL(10,2) NOT NULL,
    travel_hours          DECIMAL(6,2)  NOT NULL,
    transport_mode        ENUM('Flight', 'Train', 'Bus', 'Ferry') NOT NULL DEFAULT 'Flight',
    is_bidirectional      TINYINT(1)    NOT NULL DEFAULT 1,
    CONSTRAINT uq_routes_pair_mode UNIQUE (source_destination_id, target_destination_id, transport_mode),
    CONSTRAINT chk_routes_positive CHECK (distance_km > 0.00 AND estimated_cost >= 0.00 AND travel_hours > 0.00)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 11. Reviews table (Customer destination ratings and feedback)
CREATE TABLE reviews (
    review_id      INT AUTO_INCREMENT PRIMARY KEY,
    user_id        INT          NOT NULL,
    destination_id INT          NOT NULL,
    rating         TINYINT      NOT NULL,
    title          VARCHAR(150) NOT NULL,
    comment        TEXT         NOT NULL,
    created_at     TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP,
    CONSTRAINT uq_reviews_user_dest UNIQUE (user_id, destination_id),
    CONSTRAINT chk_reviews_rating CHECK (rating >= 1 AND rating <= 5)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
