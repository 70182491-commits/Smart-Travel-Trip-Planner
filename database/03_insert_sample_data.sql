-- ============================================================================
-- File: 03_insert_sample_data.sql
-- Project: Smart Travel & Trip Planner
-- Description: Populates categories, sample users (admin & customers),
--              all 8 required destinations, weighted graph routes,
--              sample trips, itineraries, travelers, bookings, favorites,
--              and reviews inside an ACID transaction.
-- Execution Order: 3 of 6
-- Note: Sample password hashes below are SHA-256("Admin@123") and
--       SHA-256("Travel@123") for initial academic testing; the C++ backend
--       also supports salted hashes created during live registration.
-- ============================================================================

USE smart_travel_planner;

START TRANSACTION;

-- 1. Categories
INSERT INTO categories (category_id, category_name, description, icon_name) VALUES
(1, 'Cultural & Heritage', 'Historic landmarks, museums, architecture, and ancient cities.', 'landmark'),
(2, 'Beach & Island',      'Tropical coastlines, coral reefs, crystal waters, and island resorts.', 'umbrella-beach'),
(3, 'Mountain & Nature',   'Alpine peaks, scenic lakes, hiking trails, and natural landscapes.', 'mountain'),
(4, 'Luxury & Modern',     'Futuristic skylines, luxury shopping, desert safaris, and fine dining.', 'building'),
(5, 'City & Urban',        'Cosmopolitan capitals, theater districts, street markets, and nightlife.', 'city'),
(6, 'Adventure & Wellness','Retreats, water sports, volcano treks, and cultural wellness experiences.', 'compass');

-- 2. Users (1 Admin + 3 Sample Customers)
-- SHA-256("Admin@123")  = e86f78a8a3caf0b60d8e74e5942aa6d86dc150cd3c03338aef25b7d2d7e3acc7
-- SHA-256("Travel@123") = b4a2371acf52d553af5de7a5d4841a86a95e757d10c6674584250daff34e428f
INSERT INTO users (user_id, full_name, email, password_hash, role, phone, city, country, preferred_currency, bio) VALUES
(1, 'Saim Administrator', 'admin@smarttravel.local',  'e86f78a8a3caf0b60d8e74e5942aa6d86dc150cd3c03338aef25b7d2d7e3acc7', 'admin',    '+92-300-0000001', 'Lahore',    'Pakistan', 'USD', 'Lead administrator managing destinations, routes, and academic booking queues.'),
(2, 'Ayesha Khan',        'ayesha@smarttravel.local', 'b4a2371acf52d553af5de7a5d4841a86a95e757d10c6674584250daff34e428f', 'customer', '+92-321-5550102', 'Islamabad', 'Pakistan', 'USD', 'Love cultural European cities and scenic train journeys.'),
(3, 'Omar Farooq',        'omar@smarttravel.local',   'b4a2371acf52d553af5de7a5d4841a86a95e757d10c6674584250daff34e428f', 'customer', '+92-333-5550103', 'Karachi',   'Pakistan', 'USD', 'Interested in tropical islands, scuba diving, and mountain retreats.'),
(4, 'Zara Ahmed',         'zara@smarttravel.local',   'b4a2371acf52d553af5de7a5d4841a86a95e757d10c6674584250daff34e428f', 'customer', '+92-301-5550104', 'Lahore',    'Pakistan', 'USD', 'Budget-conscious explorer planning family and solo itineraries.');

-- 3. Admins
INSERT INTO admins (admin_id, user_id, admin_title, department, access_level) VALUES
(1, 1, 'Chief Travel Operations Admin', 'Platform Operations', 'super_admin');

-- 4. Destinations (All 8 required destinations)
INSERT INTO destinations (
    destination_id, category_id, name, country, description, image_path,
    rating, estimated_budget, popularity, available_slots, best_season, recommended_days
) VALUES
(1, 1, 'Paris', 'France',
 'The City of Light blends iconic landmarks like the Eiffel Tower and Louvre Museum with riverside cafes, gothic cathedrals, and timeless art.',
 '/static/images/paris.jpg', 4.85, 1850.00, 98, 30, 'April - June, September - October', 5),

(2, 4, 'Dubai', 'UAE',
 'A dazzling desert metropolis famous for the Burj Khalifa, luxury waterfront resorts, gold souks, and thrilling evening dune safaris.',
 '/static/images/dubai.jpg', 4.78, 1600.00, 95, 35, 'November - March', 4),

(3, 2, 'Maldives', 'Maldives',
 'A tropical paradise of turquoise lagoons, overwater villas, vibrant coral reefs, and tranquil island beaches across the Indian Ocean.',
 '/static/images/maldives.jpg', 4.92, 2600.00, 93, 18, 'November - April', 5),

(4, 3, 'Switzerland', 'Switzerland',
 'Snow-capped Alpine peaks, panoramic Glacier Express trains, crystal-clear lakes in Lucerne and Interlaken, and charming mountain villages.',
 '/static/images/switzerland.jpg', 4.90, 2400.00, 91, 22, 'June - September, December - February', 6),

(5, 6, 'Bali', 'Indonesia',
 'Lush emerald rice terraces in Ubud, sacred cliffside temples, world-class surf beaches, waterfalls, and serene wellness retreats.',
 '/static/images/bali.jpg', 4.74, 1150.00, 90, 40, 'April - October', 6),

(6, 1, 'Istanbul', 'Turkey',
 'Where East meets West across the Bosphorus Strait, offering Hagia Sophia, the Blue Mosque, vibrant Grand Bazaar alleys, and rich culinary heritage.',
 '/static/images/istanbul.jpg', 4.80, 1050.00, 89, 32, 'April - May, September - November', 5),

(7, 5, 'London', 'UK',
 'A vibrant global capital featuring Big Ben, Tower Bridge, world-class free museums, West End theatres, and leafy royal parks.',
 '/static/images/london.jpg', 4.72, 1950.00, 88, 28, 'May - September', 5),

(8, 1, 'Rome', 'Italy',
 'The Eternal City showcases the Colosseum, Roman Forum, Pantheon, Vatican Museums, and unforgettable artisan gelato and trattorias.',
 '/static/images/rome.jpg', 4.86, 1700.00, 94, 26, 'April - June, September - October', 5);

-- 5. Travel Routes (Connected weighted graph across all 8 destinations)
INSERT INTO travel_routes (
    route_id, source_destination_id, target_destination_id,
    distance_km, estimated_cost, travel_hours, transport_mode, is_bidirectional
) VALUES
(1,  1, 7,  344.00, 140.00, 2.25, 'Train',  1), -- Paris <-> London (Eurostar)
(2,  1, 4,  488.00, 180.00, 4.00, 'Train',  1), -- Paris <-> Switzerland (TGV Lyria)
(3,  1, 8, 1105.00, 210.00, 2.10, 'Flight', 1), -- Paris <-> Rome
(4,  4, 8,  690.00, 165.00, 5.50, 'Train',  1), -- Switzerland <-> Rome
(5,  7, 4,  750.00, 220.00, 1.80, 'Flight', 1), -- London <-> Switzerland
(6,  8, 6, 1375.00, 230.00, 2.50, 'Flight', 1), -- Rome <-> Istanbul
(7,  1, 6, 2255.00, 290.00, 3.50, 'Flight', 1), -- Paris <-> Istanbul
(8,  6, 2, 3005.00, 340.00, 4.30, 'Flight', 1), -- Istanbul <-> Dubai
(9,  7, 2, 5470.00, 560.00, 7.00, 'Flight', 1), -- London <-> Dubai
(10, 2, 3, 3040.00, 410.00, 4.20, 'Flight', 1), -- Dubai <-> Maldives
(11, 2, 5, 7490.00, 620.00, 9.00, 'Flight', 1), -- Dubai <-> Bali
(12, 3, 5, 4560.00, 480.00, 6.20, 'Flight', 1); -- Maldives <-> Bali

-- 6. Favorites
INSERT INTO favorites (favorite_id, user_id, destination_id) VALUES
(1, 2, 1), -- Ayesha -> Paris
(2, 2, 4), -- Ayesha -> Switzerland
(3, 2, 8), -- Ayesha -> Rome
(4, 3, 3), -- Omar   -> Maldives
(5, 3, 5), -- Omar   -> Bali
(6, 4, 6); -- Zara   -> Istanbul

-- 7. Trips
INSERT INTO trips (
    trip_id, user_id, destination_id, trip_title, departure_date, return_date,
    num_travelers, preferences, estimated_budget,
    transport_cost, accommodation_cost, food_cost, activities_cost, other_cost, trip_status
) VALUES
(1, 2, 1, 'Spring Escape to Paris', '2027-04-10', '2027-04-15', 2,
 'Museums, Seine Cruise, Cafe Hopping', 3600.00, 1100.00, 1400.00, 550.00, 350.00, 200.00, 'Upcoming'),

(2, 2, 4, 'Swiss Alps Rail Adventure', '2026-08-05', '2026-08-11', 2,
 'Scenic Trains, Mountain Peaks, Lakes', 4750.00, 1400.00, 1850.00, 700.00, 550.00, 250.00, 'Completed'),

(3, 3, 3, 'Maldives Island Retreat', '2027-02-14', '2027-02-19', 2,
 'Snorkeling, Water Villa, Sunset Cruise', 5100.00, 1600.00, 2200.00, 600.00, 500.00, 200.00, 'Planned'),

(4, 4, 6, 'Historic Istanbul Explorer', '2027-05-01', '2027-05-06', 1,
 'Historic Mosques, Bosphorus Tour, Bazaar', 1050.00, 360.00, 350.00, 180.00, 110.00, 50.00, 'Upcoming'),

(5, 3, 5, 'Bali Surf & Wellness Week', '2026-09-12', '2026-09-18', 1,
 'Surfing, Rice Terraces, Yoga', 1150.00, 420.00, 360.00, 170.00, 130.00, 70.00, 'Cancelled');

-- 8. Itineraries
INSERT INTO itineraries (itinerary_id, trip_id, day_number, time_slot, activity_title, activity_description, estimated_cost) VALUES
(1, 1, 1, 'Morning',   'Arrival & Trocadero Walk',       'Check in near Champ de Mars and view the Eiffel Tower from Trocadero.', 40.00),
(2, 1, 1, 'Evening',   'Seine River Sunset Cruise',      '1-hour sightseeing cruise past Notre-Dame and illuminated bridges.',  45.00),
(3, 1, 2, 'Morning',   'Louvre Museum Guided Entry',     'Explore classical galleries and Denon Wing highlights.',               60.00),
(4, 1, 2, 'Afternoon', 'Montmartre & Sacre-Coeur',       'Walk artistic streets of Place du Tertre and panoramic basilica hill.',35.00),
(5, 2, 1, 'Morning',   'Zurich to Lucerne Scenic Train', 'Arrive in Lucerne and stroll across Chapel Bridge.',                   85.00),
(6, 2, 2, 'Morning',   'Mount Pilatus Golden Round Trip','Cable car and cogwheel railway ascent above Lake Lucerne.',           140.00),
(7, 3, 1, 'Afternoon', 'Speedboat Transfer to Atoll',    'Arrive in Male and transfer to resort lagoon.',                       180.00),
(8, 4, 1, 'Morning',   'Sultanahmet Heritage Walk',      'Visit Hagia Sophia, Blue Mosque, and Hippodrome Square.',             45.00);

-- 9. Bookings (Academic Booking Simulator records in Pending / Confirmed / Cancelled states)
INSERT INTO bookings (
    booking_id, booking_code, user_id, trip_id, destination_id,
    travelers_count, total_estimated_cost, booking_status, queue_position,
    special_requests, requested_at, processed_at, cancelled_at
) VALUES
(1, 'STP-2026-0001', 2, 1, 1, 2, 3600.00, 'Confirmed', NULL,
 'Window seats preferred on outbound flight.', '2026-12-01 10:15:00', '2026-12-01 10:20:00', NULL),

(2, 'STP-2026-0002', 2, 2, 4, 2, 4750.00, 'Confirmed', NULL,
 'Swiss Half Fare Card simulation included.',  '2026-07-10 14:00:00', '2026-07-10 14:12:00', NULL),

(3, 'STP-2026-0003', 3, 3, 3, 2, 5100.00, 'Pending',   1,
 'Vegetarian dining preference noted.',        '2026-12-14 09:30:00', NULL, NULL),

(4, 'STP-2026-0004', 4, 4, 6, 1, 1050.00, 'Pending',   2,
 'Near tram line in Sultanahmet.',             '2026-12-15 11:00:00', NULL, NULL),

(5, 'STP-2026-0005', 3, 5, 5, 1, 1150.00, 'Cancelled', NULL,
 'Rescheduling for next season.',              '2026-08-20 16:40:00', '2026-08-20 16:45:00', '2026-08-25 12:00:00');

-- 10. Travelers
INSERT INTO travelers (traveler_id, trip_id, booking_id, full_name, age, passport_reference, traveler_type, dietary_notes) VALUES
(1, 1, 1, 'Ayesha Khan',    24, 'PK-9928110', 'Adult', 'Halal'),
(2, 1, 1, 'Hira Khan',      22, 'PK-9928111', 'Adult', 'Halal'),
(3, 2, 2, 'Ayesha Khan',    24, 'PK-9928110', 'Adult', 'Halal'),
(4, 2, 2, 'Tariq Khan',     54, 'PK-4410229', 'Adult', 'None'),
(5, 3, 3, 'Omar Farooq',    27, 'PK-7712044', 'Adult', 'Vegetarian'),
(6, 3, 3, 'Bilal Farooq',   25, 'PK-7712045', 'Adult', 'None'),
(7, 4, 4, 'Zara Ahmed',     23, 'PK-6630188', 'Adult', 'Halal'),
(8, 5, 5, 'Omar Farooq',    27, 'PK-7712044', 'Adult', 'Vegetarian');

-- 11. Reviews
INSERT INTO reviews (review_id, user_id, destination_id, rating, title, comment) VALUES
(1, 2, 4, 5, 'Unforgettable Alpine Views', 'The train connections between Lucerne and Interlaken were breathtaking and effortless.'),
(2, 2, 1, 5, 'Magical Evenings by the Seine', 'Every neighborhood in Paris feels like an open-air museum.'),
(3, 3, 3, 5, 'Crystal Clear Lagoons', 'Perfect destination for snorkeling and peaceful ocean sunsets.'),
(4, 4, 6, 4, 'Amazing History and Food', 'Istanbul combines centuries of architecture with very affordable street food.');

COMMIT;
