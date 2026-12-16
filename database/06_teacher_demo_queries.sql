-- ============================================================================
-- File: 06_teacher_demo_queries.sql
-- Project: Smart Travel & Trip Planner
-- Description: Demonstration queries for viva and MySQL Workbench live checks.
--              Proves schema normalization, relational joins, ACID
--              transactions, and live Workbench-to-website synchronization.
-- Execution Order: 6 of 6 (Interactive demo script)
-- ============================================================================

USE smart_travel_planner;

-- ============================================================================
-- 1. VERIFY ALL 11 TABLES AND SAMPLE ROW COUNTS
-- ============================================================================
SELECT 'categories'    AS table_name, COUNT(*) AS row_count FROM categories
UNION ALL SELECT 'users',         COUNT(*) FROM users
UNION ALL SELECT 'admins',        COUNT(*) FROM admins
UNION ALL SELECT 'destinations',  COUNT(*) FROM destinations
UNION ALL SELECT 'favorites',     COUNT(*) FROM favorites
UNION ALL SELECT 'trips',         COUNT(*) FROM trips
UNION ALL SELECT 'bookings',      COUNT(*) FROM bookings
UNION ALL SELECT 'travelers',     COUNT(*) FROM travelers
UNION ALL SELECT 'itineraries',   COUNT(*) FROM itineraries
UNION ALL SELECT 'travel_routes', COUNT(*) FROM travel_routes
UNION ALL SELECT 'reviews',       COUNT(*) FROM reviews;

-- ============================================================================
-- 2. MULTI-TABLE RELATIONAL JOIN (5 Tables: Bookings + Users + Trips + Destinations + Categories)
-- ============================================================================
SELECT b.booking_code,
       u.full_name       AS customer,
       t.trip_title,
       d.name            AS destination,
       c.category_name   AS category,
       t.departure_date,
       t.return_date,
       b.travelers_count,
       b.total_estimated_cost,
       b.booking_status
FROM bookings b
INNER JOIN users        u ON b.user_id        = u.user_id
INNER JOIN trips        t ON b.trip_id        = t.trip_id
INNER JOIN destinations d ON b.destination_id = d.destination_id
INNER JOIN categories   c ON d.category_id    = c.category_id
ORDER BY b.requested_at DESC;

-- ============================================================================
-- 3. DESTINATION POPULARITY & AVERAGE REVIEW RATING REPORT
-- ============================================================================
SELECT d.destination_id,
       d.name,
       d.country,
       d.rating                                  AS catalog_rating,
       COUNT(r.review_id)                        AS review_count,
       ROUND(COALESCE(AVG(r.rating), d.rating), 2) AS avg_review_score,
       COUNT(DISTINCT f.favorite_id)             AS favorited_by_users,
       COUNT(DISTINCT b.booking_id)              AS total_bookings
FROM destinations d
LEFT JOIN reviews   r ON d.destination_id = r.destination_id
LEFT JOIN favorites f ON d.destination_id = f.destination_id
LEFT JOIN bookings  b ON d.destination_id = b.destination_id
GROUP BY d.destination_id, d.name, d.country, d.rating
ORDER BY total_bookings DESC, d.popularity DESC;

-- ============================================================================
-- 4. TRANSACTION DEMO: SAFE BOOKING CONFIRMATION (ROLLBACK-PROTECTED TEST)
--    Demonstrates atomic status update + slot decrement.
-- ============================================================================
START TRANSACTION;

UPDATE bookings
SET booking_status = 'Confirmed',
    queue_position = NULL,
    processed_at   = NOW()
WHERE booking_code = 'STP-2026-0003'
  AND booking_status = 'Pending';

UPDATE destinations
SET available_slots = available_slots - 2
WHERE destination_id = 3
  AND available_slots >= 2;

-- Inspect uncommitted state inside this session:
SELECT booking_code, booking_status, processed_at FROM bookings WHERE booking_code = 'STP-2026-0003';
SELECT destination_id, name, available_slots FROM destinations WHERE destination_id = 3;

-- Roll back so sample data remains untouched until live API demo (use COMMIT to persist):
ROLLBACK;

-- ============================================================================
-- 5. LIVE WORKBENCH-TO-WEBSITE SYNC DEMO (OPTIONAL TEST COMMANDS)
--    Uncomment and execute in MySQL Workbench, then refresh the web app!
-- ============================================================================
-- Example A: Update a destination budget in MySQL Workbench
-- UPDATE destinations SET estimated_budget = 1799.00 WHERE name = 'Paris';

-- Example B: Insert a new destination directly in MySQL Workbench
-- INSERT INTO destinations (category_id, name, country, description, image_path, rating, estimated_budget, popularity, available_slots, best_season, recommended_days)
-- VALUES (3, 'Banff', 'Canada', 'Turquoise glacial lakes and Rocky Mountain peaks.', '/static/images/switzerland.jpg', 4.88, 1900.00, 86, 20, 'June - September', 5);
