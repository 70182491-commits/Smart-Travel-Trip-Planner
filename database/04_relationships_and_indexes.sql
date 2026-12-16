-- ============================================================================
-- File: 04_relationships_and_indexes.sql
-- Project: Smart Travel & Trip Planner
-- Description: Adds all Foreign Key constraints (referential integrity) and
--              secondary indexes for fast searching, sorting, and joins.
-- Execution Order: 4 of 6
-- ============================================================================

USE smart_travel_planner;

-- ============================================================================
-- A. FOREIGN KEY CONSTRAINTS
-- ============================================================================

-- admins -> users
ALTER TABLE admins
    ADD CONSTRAINT fk_admins_user
    FOREIGN KEY (user_id) REFERENCES users (user_id)
    ON DELETE CASCADE ON UPDATE CASCADE;

-- destinations -> categories
ALTER TABLE destinations
    ADD CONSTRAINT fk_destinations_category
    FOREIGN KEY (category_id) REFERENCES categories (category_id)
    ON DELETE RESTRICT ON UPDATE CASCADE;

-- favorites -> users, destinations
ALTER TABLE favorites
    ADD CONSTRAINT fk_favorites_user
    FOREIGN KEY (user_id) REFERENCES users (user_id)
    ON DELETE CASCADE ON UPDATE CASCADE,
    ADD CONSTRAINT fk_favorites_destination
    FOREIGN KEY (destination_id) REFERENCES destinations (destination_id)
    ON DELETE CASCADE ON UPDATE CASCADE;

-- trips -> users, destinations
ALTER TABLE trips
    ADD CONSTRAINT fk_trips_user
    FOREIGN KEY (user_id) REFERENCES users (user_id)
    ON DELETE CASCADE ON UPDATE CASCADE,
    ADD CONSTRAINT fk_trips_destination
    FOREIGN KEY (destination_id) REFERENCES destinations (destination_id)
    ON DELETE RESTRICT ON UPDATE CASCADE;

-- bookings -> users, trips, destinations
ALTER TABLE bookings
    ADD CONSTRAINT fk_bookings_user
    FOREIGN KEY (user_id) REFERENCES users (user_id)
    ON DELETE CASCADE ON UPDATE CASCADE,
    ADD CONSTRAINT fk_bookings_trip
    FOREIGN KEY (trip_id) REFERENCES trips (trip_id)
    ON DELETE CASCADE ON UPDATE CASCADE,
    ADD CONSTRAINT fk_bookings_destination
    FOREIGN KEY (destination_id) REFERENCES destinations (destination_id)
    ON DELETE RESTRICT ON UPDATE CASCADE;

-- travelers -> trips, bookings
ALTER TABLE travelers
    ADD CONSTRAINT fk_travelers_trip
    FOREIGN KEY (trip_id) REFERENCES trips (trip_id)
    ON DELETE CASCADE ON UPDATE CASCADE,
    ADD CONSTRAINT fk_travelers_booking
    FOREIGN KEY (booking_id) REFERENCES bookings (booking_id)
    ON DELETE SET NULL ON UPDATE CASCADE;

-- itineraries -> trips
ALTER TABLE itineraries
    ADD CONSTRAINT fk_itineraries_trip
    FOREIGN KEY (trip_id) REFERENCES trips (trip_id)
    ON DELETE CASCADE ON UPDATE CASCADE;

-- travel_routes -> destinations (source & target vertices)
ALTER TABLE travel_routes
    ADD CONSTRAINT fk_routes_source_dest
    FOREIGN KEY (source_destination_id) REFERENCES destinations (destination_id)
    ON DELETE CASCADE ON UPDATE CASCADE,
    ADD CONSTRAINT fk_routes_target_dest
    FOREIGN KEY (target_destination_id) REFERENCES destinations (destination_id)
    ON DELETE CASCADE ON UPDATE CASCADE;

-- reviews -> users, destinations
ALTER TABLE reviews
    ADD CONSTRAINT fk_reviews_user
    FOREIGN KEY (user_id) REFERENCES users (user_id)
    ON DELETE CASCADE ON UPDATE CASCADE,
    ADD CONSTRAINT fk_reviews_destination
    FOREIGN KEY (destination_id) REFERENCES destinations (destination_id)
    ON DELETE CASCADE ON UPDATE CASCADE;

-- ============================================================================
-- B. PERFORMANCE INDEXES
-- ============================================================================

-- Destination search, filtering, and sorting
CREATE INDEX idx_destinations_category    ON destinations (category_id);
CREATE INDEX idx_destinations_rating      ON destinations (rating DESC);
CREATE INDEX idx_destinations_budget      ON destinations (estimated_budget ASC);
CREATE INDEX idx_destinations_popularity  ON destinations (popularity DESC);
CREATE INDEX idx_destinations_name        ON destinations (name);

-- User and trip queries
CREATE INDEX idx_users_role               ON users (role);
CREATE INDEX idx_trips_user_status        ON trips (user_id, trip_status);
CREATE INDEX idx_trips_dates              ON trips (departure_date, return_date);

-- Booking queue & status reports
CREATE INDEX idx_bookings_status_req      ON bookings (booking_status, requested_at);
CREATE INDEX idx_bookings_user_id         ON bookings (user_id);

-- Itinerary & traveler lookups
CREATE INDEX idx_itineraries_trip_day     ON itineraries (trip_id, day_number);
CREATE INDEX idx_travelers_trip_id        ON travelers (trip_id);
CREATE INDEX idx_travelers_booking_id     ON travelers (booking_id);

-- Graph adjacency lookup
CREATE INDEX idx_routes_source            ON travel_routes (source_destination_id);
CREATE INDEX idx_routes_target            ON travel_routes (target_destination_id);

-- Reviews lookup
CREATE INDEX idx_reviews_destination      ON reviews (destination_id, rating);

-- ============================================================================
-- C. INTEGRITY TRIGGERS (Replaces CHECK on FK columns disallowed in MySQL 8.4)
-- ============================================================================

DELIMITER $$

CREATE TRIGGER trg_travel_routes_before_insert
BEFORE INSERT ON travel_routes
FOR EACH ROW
BEGIN
    IF NEW.source_destination_id = NEW.target_destination_id THEN
        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = 'source_destination_id and target_destination_id must be different';
    END IF;
END$$

CREATE TRIGGER trg_travel_routes_before_update
BEFORE UPDATE ON travel_routes
FOR EACH ROW
BEGIN
    IF NEW.source_destination_id = NEW.target_destination_id THEN
        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = 'source_destination_id and target_destination_id must be different';
    END IF;
END$$

DELIMITER ;
