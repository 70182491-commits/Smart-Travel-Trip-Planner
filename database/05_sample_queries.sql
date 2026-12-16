-- ============================================================================
-- File: 05_sample_queries.sql
-- Project: Smart Travel & Trip Planner
-- Description: Core application SQL queries used by the C++ backend services
--              for destinations, graph routes, trips, bookings, and reports.
-- Execution Order: 5 of 6 (Read/DML reference queries)
-- ============================================================================

USE smart_travel_planner;

-- 1. List all active destinations with their category name, sorted by popularity
SELECT d.destination_id, d.name, d.country, c.category_name,
       d.rating, d.estimated_budget, d.popularity, d.available_slots, d.image_path
FROM destinations d
INNER JOIN categories c ON d.category_id = c.category_id
WHERE d.is_active = 1
ORDER BY d.popularity DESC;

-- 2. Search destinations by keyword and filter by category
SELECT d.destination_id, d.name, d.country, c.category_name, d.rating, d.estimated_budget
FROM destinations d
INNER JOIN categories c ON d.category_id = c.category_id
WHERE d.is_active = 1
  AND (d.name LIKE '%ar%' OR d.country LIKE '%ar%' OR d.description LIKE '%ar%')
ORDER BY d.rating DESC;

-- 3. Load weighted Graph edges (for C++ Graph: BFS, DFS, Dijkstra)
SELECT r.route_id,
       s.destination_id AS source_id, s.name AS source_name,
       t.destination_id AS target_id, t.name AS target_name,
       r.distance_km, r.estimated_cost, r.travel_hours,
       r.transport_mode, r.is_bidirectional
FROM travel_routes r
INNER JOIN destinations s ON r.source_destination_id = s.destination_id
INNER JOIN destinations t ON r.target_destination_id = t.destination_id
WHERE s.is_active = 1 AND t.is_active = 1
ORDER BY r.route_id;

-- 4. View a customer's planned/upcoming/completed/cancelled trips with destination details
SELECT t.trip_id, t.trip_title, d.name AS destination_name, d.country,
       t.departure_date, t.return_date, t.num_travelers,
       t.estimated_budget, t.trip_status
FROM trips t
INNER JOIN destinations d ON t.destination_id = d.destination_id
WHERE t.user_id = 2
ORDER BY t.departure_date ASC;

-- 5. View day-by-day itinerary for a specific trip
SELECT day_number, time_slot, activity_title, activity_description, estimated_cost
FROM itineraries
WHERE trip_id = 1
ORDER BY day_number ASC, itinerary_id ASC;

-- 6. View FIFO Pending Booking Queue (matches C++ Queue processing order)
SELECT b.booking_id, b.booking_code, u.full_name AS customer_name,
       d.name AS destination_name, b.travelers_count,
       b.total_estimated_cost, b.queue_position, b.requested_at
FROM bookings b
INNER JOIN users u        ON b.user_id = u.user_id
INNER JOIN destinations d ON b.destination_id = d.destination_id
WHERE b.booking_status = 'Pending'
ORDER BY b.requested_at ASC, b.booking_id ASC;

-- 7. View a customer's favorites
SELECT f.favorite_id, d.destination_id, d.name, d.country, d.rating, d.estimated_budget, d.image_path
FROM favorites f
INNER JOIN destinations d ON f.destination_id = d.destination_id
WHERE f.user_id = 2
ORDER BY f.created_at DESC;

-- 8. Admin summary report: bookings & total estimated cost by status
SELECT booking_status,
       COUNT(*) AS total_bookings,
       COALESCE(SUM(total_estimated_cost), 0.00) AS total_projected_budget
FROM bookings
GROUP BY booking_status
ORDER BY total_bookings DESC;
