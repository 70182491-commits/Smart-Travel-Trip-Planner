# Smart Travel & Trip Planner

A full-stack university **Data Structures (Section 4F)** semester project built with **C++17 (Crow)**, **MySQL 8.4**, and **HTML5 / CSS3 / Vanilla JavaScript**.

## Group Members
- Muhammad Arif — 70172155
- Muhammad Shahbaz — 70182491
- Muhammad Sehroz — [Roll Number]

## Features
- Destination catalog with search, category filters, and instant lookup
- Multi-stop route recommender (cost, distance, and travel time)
- Trip planning, itinerary generation, and budget calculator
- Academic booking simulator with FIFO confirmation queue
- Favorites, traveler reviews, and action history (undo stack)
- Admin Control Center (Bookings & FIFO Queue, Destinations CRUD, Customers, Reports, and Live C++ DS Inspector)

## Data Structures & Algorithms (C++)
1. **Weighted Graph (`TravelGraph`)** — Dijkstra's shortest-path algorithm, BFS, and DFS for route recommendations
2. **Hash Table (`DestinationHashTable`)** — Polynomial rolling hash with separate chaining for O(1) average lookup
3. **Linked List (`TripLinkedList`)** — Dynamic in-memory management of user trips
4. **FIFO Queue (`BookingQueue`)** — Processes pending booking requests in first-in, first-out order
5. **LIFO Stack (`ActionStack`)** — Tracks recent user actions with undo support (capacity 50)
6. **Sorting & Searching (`TravelAlgorithms`)** — Merge Sort, Bubble Sort, Linear Search, and Binary Search

## Tech Stack
- **Backend:** C++17, Crow v1.3.5, Standalone Asio, `libmysql` (MySQL C API)
- **Database:** MySQL 8.4 (11 relational tables, 3NF, InnoDB)
- **Frontend:** 14 responsive HTML5/CSS3/Vanilla JS pages
- **Build System:** CMake + Ninja (MSYS2 UCRT64 on Windows)

## Project Structure
- `config/` — Example database configuration (`db_config.json.example`)
- `database/` — SQL scripts to create schema, tables, seed data, and indexes
- `include/` & `src/` — C++ data structures, services, security, and REST API controllers
- `static/` — CSS, JavaScript, and destination images
- `templates/` — 14 HTML frontend pages
- `tests/` — Data structure unit tests (`test_data_structures.cpp`)

## How to Run Locally
1. Import the SQL scripts in `database/` into MySQL 8.4 (port `3306`, schema `smart_travel_planner`).
2. Copy `config/db_config.json.example` to `config/db_config.json` and enter your local MySQL credentials.
3. Build with CMake (`smart_travel_planner` executable) and run the server.
4. Open `http://127.0.0.1:8080` in your browser.