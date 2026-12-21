//============================================================================
// Name        : ProjectTwo.cpp
// Author      : Ashly Hernandez Arevalo
// Course      : CS 300 Data Structures and Algorithms
// Version     : 1.0
// Description : ABCU Advising Assistance Program.
//               Loads the Computer Science course catalog from a CSV file
//               into a hash table (the structure recommended in Project One),
//               then lets advisors:
//                 1. load the course data,
//                 2. print every course in alphanumeric order, and
//                 3. look up one course's title and prerequisites.
//
// Design notes:
//   - Hash table with separate chaining, keyed by course number. Lookups
//     are O(1) on average and do not depend on the order of the file.
//   - The table doubles in size (to the next prime) when it gets more than
//     75% full, so lookups stay fast as the catalog grows.
//   - The course list is sorted with merge sort, which is O(n log n) even in
//     the worst case.
//   - The whole file is validated before anything is stored. A file with any
//     error is rejected and the previously loaded data is kept, so advisors
//     never work from a partial or broken catalog.
//   - Everything is in this one file; no CSVparser or other headers are used.
//============================================================================

#include <algorithm>  // transform
#include <cctype>     // isspace, toupper
#include <fstream>    // ifstream
#include <iostream>   // cin, cout
#include <sstream>    // stringstream
#include <string>
#include <unordered_map>
#include <vector>

using namespace std;

//============================================================================
// Course object
//============================================================================

/**
 * Holds the data from one line of the course file.
 */
struct Course {
    string courseNumber;           // e.g. "CSCI300"
    string title;                  // e.g. "Introduction to Algorithms"
    vector<string> prerequisites;  // course numbers only; may be empty
};

//============================================================================
// String helpers
//============================================================================

/**
 * Remove leading and trailing whitespace (spaces, tabs, and the '\r' left
 * behind by files saved on Windows).
 */
string trim(const string& text) {
    size_t start = 0;
    while (start < text.size() && isspace(static_cast<unsigned char>(text[start]))) {
        ++start;
    }
    size_t end = text.size();
    while (end > start && isspace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return text.substr(start, end - start);
}

/**
 * Return an upper-case copy so "csci400" and "CSCI400" match.
 */
string toUpper(string text) {
    transform(text.begin(), text.end(), text.begin(),
              [](unsigned char ch) { return static_cast<char>(toupper(ch)); });
    return text;
}

/**
 * Split one line on commas and trim each field.
 * Empty trailing fields (e.g. "MATH201,Discrete Mathematics,,") are dropped.
 */
vector<string> splitLine(const string& line) {
    vector<string> tokens;
    stringstream lineStream(line);
    string field;

    while (getline(lineStream, field, ',')) {
        tokens.push_back(trim(field));
    }
    // a line ending in a comma has one more (empty) field than getline sees,
    // and trailing empty fields carry no data, so remove them
    while (!tokens.empty() && tokens.back().empty()) {
        tokens.pop_back();
    }
    return tokens;
}

//============================================================================
// Hash table of courses (separate chaining)
//============================================================================

/**
 * Stores Course objects keyed by course number.
 * Each bucket holds a singly linked list of the courses that hash to it.
 */
class CourseTable {

private:
    struct Node {
        Course course;
        Node* next;
        explicit Node(const Course& aCourse) : course(aCourse), next(nullptr) {}
    };

    vector<Node*> buckets;  // one chain per bucket; nullptr = empty
    size_t count = 0;       // number of courses stored

    static const size_t DEFAULT_SIZE = 179;     // prime spreads keys evenly
    static constexpr double MAX_LOAD = 0.75;    // grow when 75% full

    size_t bucketFor(const string& courseNumber, size_t tableSize) const;
    void rehash();
    static bool isPrime(size_t number);

public:
    CourseTable();
    ~CourseTable();

    // The table owns its nodes, so copying is disabled to prevent two
    // tables from deleting the same nodes; moving transfers ownership.
    CourseTable(const CourseTable&) = delete;
    CourseTable& operator=(const CourseTable&) = delete;
    CourseTable(CourseTable&& other) noexcept;
    CourseTable& operator=(CourseTable&& other) noexcept;

    bool insert(const Course& course);
    const Course* find(const string& courseNumber) const;
    vector<Course> toVector() const;
    void clear();
    size_t size() const { return count; }
    bool empty() const { return count == 0; }
};

/**
 * Create an empty table with the default number of buckets.
 */
CourseTable::CourseTable() : buckets(DEFAULT_SIZE, nullptr) {}

/**
 * Free every node in every chain.
 */
CourseTable::~CourseTable() {
    clear();
}

/**
 * Move constructor: take the other table's buckets and leave it empty.
 */
CourseTable::CourseTable(CourseTable&& other) noexcept
    : buckets(std::move(other.buckets)), count(other.count) {
    other.buckets.assign(DEFAULT_SIZE, nullptr);
    other.count = 0;
}

/**
 * Move assignment: free this table's nodes, then take the other's.
 */
CourseTable& CourseTable::operator=(CourseTable&& other) noexcept {
    if (this != &other) {
        clear();
        buckets = std::move(other.buckets);
        count = other.count;
        other.buckets.assign(DEFAULT_SIZE, nullptr);
        other.count = 0;
    }
    return *this;
}

/**
 * Polynomial string hash (base 31) reduced to a bucket index.
 */
size_t CourseTable::bucketFor(const string& courseNumber, size_t tableSize) const {
    size_t hashValue = 0;
    for (unsigned char ch : courseNumber) {
        hashValue = (hashValue * 31 + ch) % tableSize;
    }
    return hashValue;
}

/**
 * Return true if number is prime (used to pick the next table size).
 */
bool CourseTable::isPrime(size_t number) {
    if (number < 2) {
        return false;
    }
    for (size_t divisor = 2; divisor * divisor <= number; ++divisor) {
        if (number % divisor == 0) {
            return false;
        }
    }
    return true;
}

/**
 * Grow to the next prime at least twice the current size and move every
 * node into its new bucket. Nodes are relinked, not copied.
 */
void CourseTable::rehash() {
    size_t newSize = buckets.size() * 2 + 1;
    while (!isPrime(newSize)) {
        ++newSize;
    }

    vector<Node*> newBuckets(newSize, nullptr);
    for (Node* head : buckets) {
        Node* current = head;
        while (current != nullptr) {
            Node* nextNode = current->next;
            size_t index = bucketFor(current->course.courseNumber, newSize);
            current->next = newBuckets[index];  // push onto the new chain
            newBuckets[index] = current;
            current = nextNode;
        }
    }
    buckets.swap(newBuckets);
}

/**
 * Add a course. Returns false (and stores nothing) if a course with the
 * same number is already in the table.
 */
bool CourseTable::insert(const Course& course) {
    if (find(course.courseNumber) != nullptr) {
        return false;  // duplicate course number
    }
    if (static_cast<double>(count + 1) / buckets.size() > MAX_LOAD) {
        rehash();
    }

    size_t index = bucketFor(course.courseNumber, buckets.size());
    Node* newNode = new Node(course);

    // append to the end of the chain so courses keep their file order
    if (buckets[index] == nullptr) {
        buckets[index] = newNode;
    } else {
        Node* current = buckets[index];
        while (current->next != nullptr) {
            current = current->next;
        }
        current->next = newNode;
    }
    ++count;
    return true;
}

/**
 * Look up a course by number. Returns nullptr if it is not in the table.
 */
const Course* CourseTable::find(const string& courseNumber) const {
    Node* current = buckets[bucketFor(courseNumber, buckets.size())];
    while (current != nullptr) {
        if (current->course.courseNumber == courseNumber) {
            return &current->course;
        }
        current = current->next;
    }
    return nullptr;
}

/**
 * Copy every course into a vector (in no particular order).
 */
vector<Course> CourseTable::toVector() const {
    vector<Course> allCourses;
    allCourses.reserve(count);
    for (Node* head : buckets) {
        for (Node* current = head; current != nullptr; current = current->next) {
            allCourses.push_back(current->course);
        }
    }
    return allCourses;
}

/**
 * Delete every node and reset to the default size.
 */
void CourseTable::clear() {
    for (Node*& head : buckets) {
        Node* current = head;
        while (current != nullptr) {
            Node* nextNode = current->next;
            delete current;
            current = nextNode;
        }
        head = nullptr;
    }
    buckets.assign(DEFAULT_SIZE, nullptr);
    count = 0;
}

//============================================================================
// Sorting (merge sort by course number)
//============================================================================

/**
 * Merge the two sorted halves list[low..mid] and list[mid+1..high].
 */
void merge(vector<Course>& list, size_t low, size_t mid, size_t high) {
    vector<Course> merged;
    merged.reserve(high - low + 1);
    size_t left = low;
    size_t right = mid + 1;

    // take the smaller course number from the front of either half;
    // "<=" keeps equal keys in their original order (a stable sort)
    while (left <= mid && right <= high) {
        if (list[left].courseNumber <= list[right].courseNumber) {
            merged.push_back(list[left++]);
        } else {
            merged.push_back(list[right++]);
        }
    }
    while (left <= mid) {
        merged.push_back(list[left++]);
    }
    while (right <= high) {
        merged.push_back(list[right++]);
    }

    for (size_t i = 0; i < merged.size(); ++i) {
        list[low + i] = merged[i];
    }
}

/**
 * Sort list[low..high] by course number, lowest to highest.
 * Course numbers are letters followed by digits (CSCI100, MATH201), so
 * string comparison gives alphanumeric order.
 */
void mergeSort(vector<Course>& list, size_t low, size_t high) {
    if (low >= high) {
        return;
    }
    size_t mid = low + (high - low) / 2;
    mergeSort(list, low, mid);
    mergeSort(list, mid + 1, high);
    merge(list, low, mid, high);
}

//============================================================================
// File input and validation
//============================================================================

/**
 * Return true if following prerequisites from courseNumber leads back to a
 * course already on the current path (e.g. A requires B, B requires A).
 * state: 0 = not visited, 1 = on the current path, 2 = finished.
 */
bool hasCycle(const string& courseNumber, const CourseTable& courses,
              unordered_map<string, int>& state, vector<string>& path) {
    state[courseNumber] = 1;
    path.push_back(courseNumber);

    const Course* course = courses.find(courseNumber);
    if (course != nullptr) {
        for (const string& prereq : course->prerequisites) {
            if (state[prereq] == 1) {
                path.push_back(prereq);  // closes the loop for the message
                return true;
            }
            if (state[prereq] == 0 && hasCycle(prereq, courses, state, path)) {
                return true;
            }
        }
    }

    state[courseNumber] = 2;
    path.pop_back();
    return false;
}

/**
 * Read and validate a course file.
 *
 * Checks:
 *   1. the file exists and can be opened,
 *   2. every line has at least a course number and a title,
 *   3. no course number appears twice,
 *   4. every prerequisite is a course in the file,
 *   5. no course is (directly or indirectly) its own prerequisite.
 *
 * Every error found is printed with its line number. Returns true and fills
 * "courses" only if the whole file is valid.
 */
bool loadCourses(const string& fileName, CourseTable& courses) {
    ifstream inputFile(fileName);
    if (!inputFile.is_open()) {
        cout << "Error: could not open \"" << fileName << "\"." << endl;
        cout << "Check the file name and that the file is in the same folder "
                "as the program, or enter the full path." << endl;
        return false;
    }

    CourseTable loaded;                       // build in a separate table
    unordered_map<string, int> lineOfCourse;  // course number -> line number
    int errorCount = 0;
    int lineNumber = 0;
    string line;

    // ---------- Pass 1: parse each line into a Course ----------
    while (getline(inputFile, line)) {
        ++lineNumber;

        // ignore a UTF-8 byte order mark that some editors add to line 1
        if (lineNumber == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) {
            line.erase(0, 3);
        }
        if (trim(line).empty()) {
            continue;  // skip blank lines
        }

        vector<string> tokens = splitLine(line);

        // check 2: at least a course number and a title
        if (tokens.size() < 2 || tokens[0].empty() || tokens[1].empty()) {
            cout << "  Line " << lineNumber << ": a course number and a title "
                    "are required." << endl;
            ++errorCount;
            continue;
        }

        Course course;
        course.courseNumber = toUpper(tokens[0]);
        course.title = tokens[1];
        for (size_t i = 2; i < tokens.size(); ++i) {
            if (!tokens[i].empty()) {
                course.prerequisites.push_back(toUpper(tokens[i]));
            }
        }

        // check 3: no duplicate course numbers
        if (!loaded.insert(course)) {
            cout << "  Line " << lineNumber << ": " << course.courseNumber
                 << " is already listed on line "
                 << lineOfCourse[course.courseNumber] << "." << endl;
            ++errorCount;
            continue;
        }
        lineOfCourse[course.courseNumber] = lineNumber;
    }
    inputFile.close();

    // ---------- Pass 2: check prerequisites ----------
    // Done after the whole file is read, because a prerequisite may appear
    // on a later line than the course that needs it.
    vector<Course> allCourses = loaded.toVector();
    if (!allCourses.empty()) {
        mergeSort(allCourses, 0, allCourses.size() - 1);  // stable error order
    }

    for (const Course& course : allCourses) {
        for (const string& prereq : course.prerequisites) {
            // check 4: every prerequisite must exist
            if (loaded.find(prereq) == nullptr) {
                cout << "  Line " << lineOfCourse[course.courseNumber] << ": "
                     << course.courseNumber << " lists prerequisite " << prereq
                     << ", which is not a course in the file." << endl;
                ++errorCount;
            } else if (prereq == course.courseNumber) {
                cout << "  Line " << lineOfCourse[course.courseNumber] << ": "
                     << course.courseNumber << " lists itself as a prerequisite."
                     << endl;
                ++errorCount;
            }
        }
    }

    // check 5: no circular prerequisites (only if the links are all valid)
    if (errorCount == 0) {
        unordered_map<string, int> state;
        for (const Course& course : allCourses) {
            vector<string> path;
            if (state[course.courseNumber] == 0 &&
                hasCycle(course.courseNumber, loaded, state, path)) {
                cout << "  Circular prerequisites: ";
                for (size_t i = 0; i < path.size(); ++i) {
                    cout << path[i] << (i + 1 < path.size() ? " -> " : "");
                }
                cout << endl;
                ++errorCount;
                break;
            }
        }
    }

    if (loaded.empty() && errorCount == 0) {
        cout << "Error: \"" << fileName << "\" does not contain any courses." << endl;
        return false;
    }
    if (errorCount > 0) {
        cout << "The file was not loaded because of " << errorCount
             << (errorCount == 1 ? " error" : " errors")
             << " listed above." << endl;
        return false;
    }

    // the file is valid: replace whatever was loaded before
    courses = std::move(loaded);
    cout << courses.size() << " courses loaded from \"" << fileName << "\"." << endl;
    return true;
}

//============================================================================
// Output
//============================================================================

/**
 * Option 2: print every course, sorted alphanumerically by course number.
 */
void printCourseList(const CourseTable& courses) {
    // a hash table keeps no order, so copy the courses out and sort them
    vector<Course> sortedCourses = courses.toVector();
    mergeSort(sortedCourses, 0, sortedCourses.size() - 1);

    cout << "Here is a sample schedule:" << endl;
    cout << endl;
    for (const Course& course : sortedCourses) {
        cout << course.courseNumber << ", " << course.title << endl;
    }
}

/**
 * Option 3: print one course's title and its prerequisites
 * (course numbers on one line, then each prerequisite's title).
 */
void printCourseInformation(const CourseTable& courses, const string& courseNumber) {
    const Course* course = courses.find(courseNumber);
    if (course == nullptr) {
        cout << "Course " << courseNumber << " was not found. Use option 2 "
                "to see every course number." << endl;
        return;
    }

    cout << course->courseNumber << ", " << course->title << endl;

    if (course->prerequisites.empty()) {
        cout << "Prerequisites: None" << endl;
        return;
    }

    cout << "Prerequisites: ";
    for (size_t i = 0; i < course->prerequisites.size(); ++i) {
        cout << course->prerequisites[i];
        if (i + 1 < course->prerequisites.size()) {
            cout << ", ";
        }
    }
    cout << endl;

    // list each prerequisite's title so advisors don't have to look it up
    for (const string& prereqNumber : course->prerequisites) {
        const Course* prereq = courses.find(prereqNumber);
        if (prereq != nullptr) {
            cout << "    " << prereq->courseNumber << ", " << prereq->title << endl;
        }
    }
}

//============================================================================
// Menu and input handling
//============================================================================

/**
 * Print the main menu.
 */
void displayMenu() {
    cout << endl;
    cout << "  1. Load Data Structure." << endl;
    cout << "  2. Print Course List." << endl;
    cout << "  3. Print Course." << endl;
    cout << "  9. Exit" << endl;
    cout << endl;
    cout << "What would you like to do? ";
}

/**
 * Read one whole line from the user. Returns false at end of input.
 * Reading whole lines (instead of cin >> number) means input such as
 * "abc" or "3 4" can never leave cin in a failed state.
 */
bool readLine(string& input) {
    if (!getline(cin, input)) {
        return false;
    }
    input = trim(input);
    return true;
}

/**
 * Convert a menu entry to a number. Returns -1 if it is not a whole number.
 */
int parseMenuChoice(const string& input) {
    if (input.empty() || input.size() > 9) {
        return -1;
    }
    for (char ch : input) {
        if (!isdigit(static_cast<unsigned char>(ch))) {
            return -1;
        }
    }
    return stoi(input);
}

/**
 * The one and only main() method.
 */
int main() {
    CourseTable courses;
    string input;
    int choice = 0;

    cout << "Welcome to the course planner." << endl;

    while (choice != 9) {
        displayMenu();
        if (!readLine(input)) {
            break;  // end of input (e.g. Ctrl+D / Ctrl+Z): exit cleanly
        }

        choice = parseMenuChoice(input);
        cout << endl;

        switch (choice) {

        case 1: {
            cout << "Enter the name of the course data file: ";
            string fileName;
            if (!readLine(fileName)) {
                choice = 9;
                break;
            }
            // allow a path pasted with surrounding quotes
            if (fileName.size() >= 2 && fileName.front() == '"' && fileName.back() == '"') {
                fileName = fileName.substr(1, fileName.size() - 2);
            }
            if (fileName.empty()) {
                cout << "Error: no file name was entered." << endl;
                break;
            }
            loadCourses(fileName, courses);
            break;
        }

        case 2:
            if (courses.empty()) {
                cout << "Please load the course data first (option 1)." << endl;
            } else {
                printCourseList(courses);
            }
            break;

        case 3: {
            if (courses.empty()) {
                cout << "Please load the course data first (option 1)." << endl;
                break;
            }
            cout << "What course do you want to know about? ";
            string courseNumber;
            if (!readLine(courseNumber)) {
                choice = 9;
                break;
            }
            if (courseNumber.empty()) {
                cout << "Error: no course number was entered." << endl;
                break;
            }
            printCourseInformation(courses, toUpper(courseNumber));
            break;
        }

        case 9:
            break;

        default:
            if (input.empty()) {
                cout << "Please enter a menu option (1, 2, 3 or 9)." << endl;
            } else {
                cout << input << " is not a valid option." << endl;
            }
            break;
        }
    }

    cout << "Thank you for using the course planner!" << endl;
    return 0;
}
