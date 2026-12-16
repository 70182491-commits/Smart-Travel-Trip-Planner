#include "algorithms.h"
#include "graph.h"
#include "hash_table.h"
#include "linked_list.h"
#include "queue.h"
#include "stack.h"

#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

static std::vector<Destination> buildSampleDestinations() {
    return {
        {1, 1, "Cultural & Heritage", "Paris",       "France",      "Eiffel Tower & Louvre", "/static/images/paris.jpg",       4.85, 1850.0, 98, 30, "Spring", 5, true},
        {2, 4, "Luxury & Modern",     "Dubai",       "UAE",         "Burj Khalifa & Safari", "/static/images/dubai.jpg",       4.78, 1600.0, 95, 35, "Winter", 4, true},
        {3, 2, "Beach & Island",      "Maldives",    "Maldives",    "Turquoise Lagoons",     "/static/images/maldives.jpg",    4.92, 2600.0, 93, 18, "Winter", 5, true},
        {4, 3, "Mountain & Nature",   "Switzerland", "Switzerland", "Alps & Scenic Trains",  "/static/images/switzerland.jpg", 4.90, 2400.0, 91, 22, "Summer", 6, true},
        {5, 6, "Adventure & Wellness","Bali",        "Indonesia",   "Ubud & Beaches",        "/static/images/bali.jpg",        4.74, 1150.0, 90, 40, "Dry",    6, true},
        {6, 1, "Cultural & Heritage", "Istanbul",    "Turkey",      "Bosphorus & Mosques",   "/static/images/istanbul.jpg",    4.80, 1050.0, 89, 32, "Spring", 5, true},
        {7, 5, "City & Urban",        "London",      "UK",          "Big Ben & Museums",     "/static/images/london.jpg",      4.72, 1950.0, 88, 28, "Summer", 5, true},
        {8, 1, "Cultural & Heritage", "Rome",        "Italy",       "Colosseum & Vatican",   "/static/images/rome.jpg",        4.86, 1700.0, 94, 26, "Spring", 5, true}
    };
}

static void testGraph() {
    std::cout << "\n=== Testing TravelGraph (BFS, DFS, Dijkstra) ===\n";
    TravelGraph graph;
    auto dests = buildSampleDestinations();
    for (const auto& d : dests) {
        graph.addVertex(d.destination_id, d.name);
    }
    graph.addVertex(99, "Isolated Island");

    assert(graph.vertexCount() == 9);
    assert(graph.addEdge({1, 1, 7, "Paris", "London", 344, 140, 2.25, "Train"}, true));
    assert(graph.addEdge({2, 1, 4, "Paris", "Switzerland", 488, 180, 4.00, "Train"}, true));
    assert(graph.addEdge({3, 1, 8, "Paris", "Rome", 1105, 210, 2.10, "Flight"}, true));
    assert(graph.addEdge({4, 4, 8, "Switzerland", "Rome", 690, 165, 5.50, "Train"}, true));
    assert(graph.addEdge({6, 8, 6, "Rome", "Istanbul", 1375, 230, 2.50, "Flight"}, true));
    assert(graph.addEdge({8, 6, 2, "Istanbul", "Dubai", 3005, 340, 4.30, "Flight"}, true));
    assert(graph.addEdge({10, 2, 3, "Dubai", "Maldives", 3040, 410, 4.20, "Flight"}, true));
    assert(graph.addEdge({12, 3, 5, "Maldives", "Bali", 4560, 480, 6.20, "Flight"}, true));
    assert(!graph.addEdge({99, 1, 1, "Paris", "Paris", 10, 10, 1, "Train"}, true)); // self-loop rejected

    std::cout << graph.displayGraph();

    auto bfs_order = graph.bfs(1);
    auto dfs_order = graph.dfs(1);
    assert(bfs_order.size() == 8); // All 8 connected destinations, excluding isolated 99
    assert(dfs_order.size() == 8);
    assert(bfs_order[0] == 1);
    assert(dfs_order[0] == 1);

    // Shortest route by cost from Paris (1) to Maldives (3):
    // Paris(1) -> Rome(8) [$210] -> Istanbul(6) [$230] -> Dubai(2) [$340] -> Maldives(3) [$410] = $1190
    auto rec = graph.dijkstraShortestPath(1, 3, RouteMetric::Cost);
    assert(rec.found);
    assert(rec.path_ids.size() == 5);
    assert(rec.path_ids.front() == 1 && rec.path_ids.back() == 3);
    assert(std::abs(rec.total_cost - 1190.0) < 0.01);

    // Unreachable vertex test
    auto unreachable = graph.dijkstraShortestPath(1, 99, RouteMetric::Distance);
    assert(!unreachable.found);
    std::cout << "[PASS] TravelGraph BFS, DFS, Dijkstra, and unreachable-node checks passed.\n";
}

static void testHashTable() {
    std::cout << "\n=== Testing DestinationHashTable (Separate Chaining) ===\n";
    // Small bucket size (5) deliberately triggers collisions across 8 destinations
    DestinationHashTable ht(5);
    auto dests = buildSampleDestinations();
    for (const auto& d : dests) {
        ht.indexDestination(d);
    }

    assert(ht.size() == 16); // 8 id keys + 8 name keys
    assert(ht.collisionCount() > 0);
    std::cout << ht.displayEntries();

    Destination found;
    assert(ht.searchByName("  pArIs ", found));
    assert(found.destination_id == 1 && found.country == "France");

    assert(ht.searchById(4, found));
    assert(found.name == "Switzerland");

    assert(!ht.searchByName("Atlantis", found));

    // Delete and verify
    assert(ht.remove("name:paris"));
    assert(!ht.searchByName("Paris", found));
    assert(!ht.remove("name:paris"));
    assert(ht.size() == 15);
    std::cout << "[PASS] DestinationHashTable insert, search, collision handling, and delete passed.\n";
}

static void testLinkedList() {
    std::cout << "\n=== Testing TripLinkedList ===\n";
    TripLinkedList list;
    assert(list.isEmpty());

    TripRecord t1{101, 2, 1, "Paris", "France", "Spring in Paris", "2027-04-10", "2027-04-15", 2, "Museums", 3600, 1100, 1400, 550, 350, 200, "Upcoming"};
    TripRecord t2{102, 2, 4, "Switzerland", "Switzerland", "Swiss Rail", "2027-08-05", "2027-08-11", 2, "Trains", 4750, 1400, 1850, 700, 550, 250, "Planned"};
    TripRecord t3{103, 2, 8, "Rome", "Italy", "Rome History", "2027-10-01", "2027-10-05", 1, "Colosseum", 1700, 500, 650, 250, 200, 100, "Planned"};

    list.insertTrip(t1);
    list.insertTrip(t2);
    list.insertTrip(t3);
    assert(list.size() == 3);
    std::cout << list.displayTrips();

    TripRecord out;
    assert(list.searchTrip(102, out) && out.trip_title == "Swiss Rail");
    assert(list.searchTripsByKeyword("rome").size() == 1);

    assert(list.deleteTrip(102)); // middle delete
    assert(list.deleteTrip(101)); // head delete
    assert(list.deleteTrip(103)); // tail delete
    assert(!list.deleteTrip(999)); // missing
    assert(list.isEmpty());
    std::cout << "[PASS] TripLinkedList insert, search, keyword search, and delete passed.\n";
}

static void testQueue() {
    std::cout << "\n=== Testing BookingQueue (FIFO) ===\n";
    BookingQueue queue;
    assert(queue.isEmpty());

    BookingRequest b1{1, "STP-2026-0001", 2, "Ayesha", 1, 1, "Paris", 2, 3600, "Pending", "", "2026-12-15 10:00:00"};
    BookingRequest b2{2, "STP-2026-0002", 3, "Omar", 3, 3, "Maldives", 2, 5100, "Pending", "", "2026-12-15 10:05:00"};
    BookingRequest b3{3, "STP-2026-0003", 4, "Zara", 4, 6, "Istanbul", 1, 1050, "Pending", "", "2026-12-15 10:10:00"};

    queue.enqueue(b1);
    queue.enqueue(b2);
    queue.enqueue(b3);
    assert(queue.size() == 3);
    std::cout << queue.displayQueue();

    BookingRequest peeked;
    assert(queue.peek(peeked) && peeked.booking_code == "STP-2026-0001");

    assert(queue.removeByBookingId(2)); // cancel middle item
    assert(queue.size() == 2);

    BookingRequest first_out, second_out;
    assert(queue.dequeue(first_out) && first_out.booking_code == "STP-2026-0001");
    assert(queue.dequeue(second_out) && second_out.booking_code == "STP-2026-0003");
    assert(!queue.dequeue(second_out)); // empty guard
    assert(queue.isEmpty());
    std::cout << "[PASS] BookingQueue FIFO enqueue, peek, remove, and dequeue passed.\n";
}

static void testStack() {
    std::cout << "\n=== Testing ActionStack (LIFO) ===\n";
    ActionStack stack(3); // capacity 3 to test bounded eviction
    stack.push({2, "VIEW_DESTINATION", "Paris", "Opened details", "10:00"});
    stack.push({2, "ADD_FAVORITE", "Switzerland", "Saved favorite", "10:02"});
    stack.push({2, "PLAN_TRIP", "Paris Spring", "2 travelers", "10:05"});
    stack.push({2, "SUBMIT_BOOKING", "STP-2026-0001", "Pending queue", "10:08"});

    assert(stack.size() == 3); // oldest action evicted
    std::cout << stack.displayHistory();

    UserAction top;
    assert(stack.peek(top) && top.action_type == "SUBMIT_BOOKING");

    UserAction popped;
    assert(stack.pop(popped) && popped.action_type == "SUBMIT_BOOKING");
    assert(stack.pop(popped) && popped.action_type == "PLAN_TRIP");
    assert(stack.pop(popped) && popped.action_type == "ADD_FAVORITE");
    assert(!stack.pop(popped)); // empty guard
    std::cout << "[PASS] ActionStack LIFO push, peek, bounded capacity, and pop passed.\n";
}

static void testSearchingAndSorting() {
    std::cout << "\n=== Testing Searching & Sorting Algorithms ===\n";
    auto dests = buildSampleDestinations();

    // 1. Linear search
    auto linear_matches = TravelAlgorithms::linearSearchDestinations(dests, "turkey");
    assert(linear_matches.size() == 1 && linear_matches[0].name == "Istanbul");

    // 2. Bubble sort by rating descending
    auto bubble_dests = dests;
    TravelAlgorithms::bubbleSortDestinations(bubble_dests, DestinationSortBy::Rating, false);
    assert(bubble_dests.front().name == "Maldives"); // 4.92
    assert(bubble_dests.back().name == "London");    // 4.72

    // 3. Merge sort by estimated_budget ascending
    auto merge_budget = dests;
    TravelAlgorithms::mergeSortDestinations(merge_budget, DestinationSortBy::EstimatedBudget, true);
    assert(merge_budget.front().name == "Istanbul"); // $1050
    assert(merge_budget.back().name == "Maldives");  // $2600

    // 4. Merge sort by name ascending + Binary search by name
    auto merge_names = dests;
    TravelAlgorithms::mergeSortDestinations(merge_names, DestinationSortBy::Name, true);
    int idx_switz = TravelAlgorithms::binarySearchDestinationByName(merge_names, "switzerland");
    assert(idx_switz >= 0 && merge_names[idx_switz].name == "Switzerland");
    assert(TravelAlgorithms::binarySearchDestinationByName(merge_names, "Tokyo") == -1);

    // 5. Binary search by ID
    int idx_id6 = TravelAlgorithms::binarySearchDestinationById(dests, 6);
    assert(idx_id6 == 5 && dests[idx_id6].name == "Istanbul");
    assert(TravelAlgorithms::binarySearchDestinationById(dests, 999) == -1);

    std::cout << "[PASS] Linear Search, Binary Search, Bubble Sort, and Merge Sort passed.\n";
}

int main() {
    testGraph();
    testHashTable();
    testLinkedList();
    testQueue();
    testStack();
    testSearchingAndSorting();
    std::cout << "\nALL PHASE 4 DATA STRUCTURE TESTS PASSED SUCCESSFULLY.\n";
    return 0;
}
