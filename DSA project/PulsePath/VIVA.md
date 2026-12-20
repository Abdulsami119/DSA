# PulsePath: Viva Questions and Answers

## Data structures

**1. Which data structures did you implement, and where is each used?**
Linked list (road lists, status history, routes), binary heap (waiting list and
Dijkstra), hash table (active cases, ambulances, hospitals), AVL tree (discharged
history), weighted graph (city map). All are written from scratch with no STL containers.

**2. Why a heap for waiting emergencies?**
We always need the most urgent case. A heap gives it in O(1) with `peek` and removes it
in O(log n). Sorting a list after every insert would cost O(n log n) each time.

**3. How does the heap order equal-severity cases?**
`hasHigherPriority` compares severity first (higher wins). If equal, the smaller arrival
number wins. Arrival numbers are unique, so the order is always fully decided.

**4. How is one heap class used for two purposes?**
It is a template. The stored type supplies `hasHigherPriority`. `WaitingEntry` means
"higher severity first" and `DijkstraEntry` means "smaller distance first".

**5. How do you edit or cancel a case that is inside the heap?**
I scan the array to find its position, O(n). Then `replaceAt` or `removeAt` puts the last
item in that spot and repairs the order, O(log n). A changed item may need to move up or
down, so I try sift-up first and sift-down only if it did not move.

**6. Why does the hash table use separate chaining?**
Two IDs that hash to the same bucket go into that bucket's linked list. It is simple,
deletion is easy, and it reuses my linked list. When the load factor passes 0.75 the
table doubles its buckets and re-inserts everything, so chains stay short.

**7. What is the hash table's complexity?**
O(1) on average for insert, find and remove. The worst case is O(n) if all keys collide.
A rehash is O(n) but rare, so insertion is O(1) amortised.

**8. Why is the AVL tree used for history and not the hash table?**
History needs lookup by ID and a sorted listing. The hash table has no order. The AVL
tree finds a case in O(log n) and an in-order traversal prints all cases sorted in O(n).

**9. What is the balance factor, and why limit it to -1, 0, +1?**
It is the height of the left subtree minus the height of the right. Keeping it that small
stops the tree from leaning, so the height stays O(log n). My test shows 100 ascending
inserts give height at most 8, where a plain tree would give 100.

**10. When is a single rotation enough, and when do you need a double rotation?**
Left-left needs one right rotation and right-right needs one left rotation. When the tall
side's child leans the opposite way (left-right or right-left), a single rotation just
flips the lean, so we rotate that child first and then the node.

**11. How does AVL deletion work with two children?**
Copy the in-order successor (smallest key in the right subtree) into the node, then delete
the successor from the right subtree. The successor has no left child, so removing it is
easy. Then `rebalance` runs on the way back up.

**12. Why do `LinkedList`, `Heap`, `HashTable` and `AVLTree` have a destructor, copy
constructor and assignment operator?**
They own memory created with `new`. Without them, copying would share pointers and cause
double deletes. An `Emergency` holds a history list and is copied into the AVL tree at
discharge, so copying has to be safe.

**13. Why are the templates in header files only?**
The compiler needs the full template definition wherever a type is used, so they cannot
be split into a `.cpp` file.

**14. Why does `Graph` forbid copying (`= delete`)?**
It owns raw arrays and the project never needs a copy. Forbidding it is simpler than
writing a copy constructor. This is also why loading builds a new `System` and swaps a pointer.

## Graph and Dijkstra

**15. How is the graph stored?**
An array of adjacency lists. `adjacency[i]` is a linked list of the roads leaving node i.
A road between a and b is stored twice, once in each list, with the same length.

**16. Are roads directed or undirected?**
Undirected (two-way) with equal length in both directions. Every `addRoad(a, b, length)` inserts
an entry in both `adjacency[a]` and `adjacency[b]`.

**17. How does Dijkstra work in your project?**
Distance of the source is 0 and everything else is unknown. I repeatedly take the closest
unprocessed node from the heap and try to improve its neighbours using `distance + road
length`. When a better distance is found I store it, remember the previous node, and push
it to the heap. Path reconstruction walks the `previous` array backward.

**18. Why a heap in Dijkstra?**
We always need the unprocessed node with the smallest distance. A heap gives it in O(log n)
instead of scanning all nodes in O(n), which gives O((V + E) log V) overall.

**19. What is lazy deletion?**
My heap has no decrease-key. When a node gets a better distance I push a new entry and
leave the old one. When an old entry is popped and its distance is larger than the
stored distance, it is skipped.

**20. Why can Dijkstra not handle negative roads?**
It assumes the first time a node is taken from the heap its distance is final. A negative
road could later make it shorter. `addRoad` rejects lengths of 0 or less.

**21. Is distance the number of roads or their total length?**
The total length. The test shows the direct road 0-3 is 20 long, but the route through
node 2 is only 11, so the longer route in hops is the shorter route in distance.

**22. Why run Dijkstra only once per dispatch?**
Roads are two-way, so the distance from the patient to an ambulance equals the distance
from the ambulance to the patient. One run from the patient gives the distance to every
ambulance and hospital.

**23. How do you break ties between equal distances?**
The smaller ambulance or hospital ID wins. The hash table visits entries in bucket order,
not ID order, so this needs explicit code (`distance == best && id < bestId`).

## System design and workflow

**24. Walk through a dispatch.**
Peek at the top heap entry. Run Dijkstra from the patient. Choose the nearest free
ambulance and nearest hospital with a free bed. If either is missing, show a message and
change nothing. Otherwise remove the case from the heap, make the ambulance busy,
reserve a bed, store both IDs, and set the status to Dispatched.

**25. Why `peek` before `removeTop`?**
If the dispatch fails, the case must stay in the heap. Looking first means I never have
to put it back.

**26. What if the top case cannot be dispatched but a lower one could?**
Nothing is dispatched. This follows the specified workflow, and a test shows it. The
dispatcher must wait for a free ambulance or a free hospital bed (or reachable node).

**27. Why does the bed stay reserved after "Delivered"?**
The patient is in the hospital and still uses the bed. It is freed at discharge.

**28. Why is the ambulance moved to the hospital on delivery?**
It is physically there, so the next dispatch must measure its distance from the hospital.

**29. Why does a failed operation never leave partial changes?**
Every function checks all conditions first and changes data only when all pass.

**30. How are ambulances, hospitals, and patients shown on the GUI map?**
Hospitals and active patients are drawn as static icons at their respective nodes. Free
ambulances sit statically at their nodes, while a dispatched ambulance animates smoothly along
the shortest route (`routeToPatient` then `routeToHospital`) until marked delivered.

**31. How do you stop invalid status changes?**
`markDelivered` accepts only Dispatched cases and `dischargePatient` accepts only
Delivered cases. Edit and cancel accept only Waiting cases. Each gives its own message.

**32. How are discharged IDs kept unique?**
`addEmergency` checks both the hash table and the AVL tree.

## Files, testing and interface

**33. How do you handle damaged input files?**
Strict parsing: my own whole-number parser, field counts, ranges, duplicates, references
to existing nodes, ambulances and hospitals, and upper limits on counts. The error names
the file and line. Loading builds a new `System` and replaces the old one only on success.

**34. Why save the arrival counter and event counter?**
Without them a reloaded system would reuse numbers, which would break the "earlier
arrival first" rule.

**35. How did you test it?**
Eleven test programs with 315 checks. Distances were calculated by hand from small maps.
`test_main.cpp` covers the core edge cases and full workflow. Refusals are always checked
for the message and for "nothing changed".

**36. How is the GUI connected to the engine?**
Buttons call the same `System` functions as the console and show the same messages. The
GUI contains no business rules. After a dispatch it draws and animates the `DispatchInfo`
it received.

**37. Which standard library parts did you use?**
`string`, `iostream`, `fstream`, `sstream`, `cstdio` and `cmath`. No `vector`, `list`,
`map`, `queue` or `priority_queue`.

## Improvements

**38. What would you improve?**
Store each waiting case's heap index so edit and cancel are O(log n). Support one-way
roads (Dijkstra per ambulance). Allow multi-word names. Write all four files to temporary
names and rename them, to make saving atomic.