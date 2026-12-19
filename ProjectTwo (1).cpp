//============================================================================
// Name        : Project2.cpp
// Author      : Elisabet Santoyo
// Version     :
// Copyright   : Your copyright notice
// Description : CS 300 Project Two - ABCU Advising Assistance Program
//============================================================================

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <memory>
#include <utility>

using namespace std;

// Define the course structure.
struct Course {
    string number;
    string title;
    vector<string> prerequisites;
};

// Remove unnecessary whitespace.
string trim(const string& value) {
    size_t first = value.find_first_not_of(" \t\r\n");

    if (first == string::npos) {
        return "";
    }

    return value.substr(first,
        value.find_last_not_of(" \t\r\n") - first + 1);
}

// Convert course numbers to uppercase.
string upper(string value) {
    for (char& ch : value) {
        ch = static_cast<char>(
            toupper(static_cast<unsigned char>(ch)));
    }

    return value;
}

// Binary search tree for storing courses.
class CourseTree {
private:
    struct Node {
        Course course;
        unique_ptr<Node> left, right;

        explicit Node(const Course& value) : course(value) {}
    };

    unique_ptr<Node> root;

    // Insert smaller course numbers on the left
    // and larger course numbers on the right.
    bool insert(unique_ptr<Node>& node, const Course& course) {
        if (!node) {
            node.reset(new Node(course));
            return true;
        }

        if (course.number < node->course.number) {
            return insert(node->left, course);
        }

        if (course.number > node->course.number) {
            return insert(node->right, course);
        }

        return false;
    }

    // In-order traversal prints courses in alphanumeric order.
    void print(const Node* node) const {
        if (!node) {
            return;
        }

        print(node->left.get());

        cout << node->course.number << ", "
             << node->course.title << '\n';

        print(node->right.get());
    }

    // Verify that every prerequisite exists in the tree.
    bool validate(const Node* node) const {
        if (!node) {
            return true;
        }

        for (const string& prerequisite :
             node->course.prerequisites) {

            if (!find(prerequisite)) {
                cout << "Error: Missing prerequisite "
                     << prerequisite << " for "
                     << node->course.number << ".\n";

                return false;
            }
        }

        return validate(node->left.get()) &&
               validate(node->right.get());
    }

public:
    bool insert(const Course& course) {
        return insert(root, course);
    }

    bool empty() const {
        return !root;
    }

    void clear() {
        root.reset();
    }

    void printList() const {
        print(root.get());
    }

    bool validate() const {
        return validate(root.get());
    }

    // Search for a course by its course number.
    const Course* find(const string& number) const {
        const Node* current = root.get();

        while (current) {
            if (number == current->course.number) {
                return &current->course;
            }

            if (number < current->course.number) {
                current = current->left.get();
            } else {
                current = current->right.get();
            }
        }

        return nullptr;
    }
};

// Read the CSV file and load courses into the tree.
bool loadCourses(const string& filename, CourseTree& tree) {
    tree.clear();

    ifstream file(filename.c_str());

    if (!file) {
        cout << "Error: Unable to open file.\n";
        return false;
    }

    // Build a temporary tree to prevent invalid data
    // from being used by the menu.
    CourseTree pending;

    string line;
    int lineNumber = 0;

    while (getline(file, line)) {
        ++lineNumber;

        if (trim(line).empty()) {
            continue;
        }

        vector<string> fields;
        string field;
        istringstream row(line);

        // Separate the comma-separated fields.
        while (getline(row, field, ',')) {
            fields.push_back(trim(field));
        }

        // Remove empty trailing prerequisite columns.
        while (fields.size() > 2 && fields.back().empty()) {
            fields.pop_back();
        }

        // Each course must have a number and title.
        if (fields.size() < 2 ||
            fields[0].empty() ||
            fields[1].empty()) {

            cout << "Error: Invalid course on line "
                 << lineNumber << ".\n";

            return false;
        }

        Course course;
        course.number = upper(fields[0]);
        course.title = fields[1];

        // Store the prerequisite course numbers.
        for (size_t i = 2; i < fields.size(); ++i) {
            if (fields[i].empty()) {
                cout << "Error: Empty prerequisite on line "
                     << lineNumber << ".\n";

                return false;
            }

            course.prerequisites.push_back(upper(fields[i]));
        }

        // Prevent duplicate courses.
        if (!pending.insert(course)) {
            cout << "Error: Duplicate course "
                 << course.number << ".\n";

            return false;
        }
    }

    if (file.bad() || pending.empty()) {
        cout << "Error: File is empty or could not be read.\n";
        return false;
    }

    // Validate prerequisites after all courses are loaded.
    if (!pending.validate()) {
        return false;
    }

    tree = std::move(pending);

    return true;
}

// Print an individual course and its prerequisites.
void printCourse(const CourseTree& tree, const string& number) {
    const Course* course = tree.find(upper(trim(number)));

    if (!course) {
        cout << "Error: Course not found.\n";
        return;
    }

    cout << course->number << ", "
         << course->title << '\n';

    cout << "Prerequisites:\n";

    if (course->prerequisites.empty()) {
        cout << "None\n";
    }

    for (const string& number : course->prerequisites) {
        const Course* prerequisite = tree.find(number);

        if (prerequisite) {
            cout << prerequisite->number << ", "
                 << prerequisite->title << '\n';
        }
    }
}

// Main program and menu.
int main() {
    CourseTree tree;
    bool loaded = false;
    string choice;

    cout << "Welcome to the course planner.\n";

    while (true) {
        cout << "\n1. Load Data Structure.\n";
        cout << "2. Print Course List.\n";
        cout << "3. Print Course.\n";
        cout << "9. Exit.\n";

        cout << "\nWhat would you like to do? ";

        if (!getline(cin, choice)) {
            break;
        }

        choice = trim(choice);

        if (choice == "9") {
            break;
        }

        // Option 1: Load course data.
        if (choice == "1") {
            string filename;

            cout << "Enter the course data file name: ";

            if (!getline(cin, filename)) {
                break;
            }

            loaded = loadCourses(trim(filename), tree);

            if (loaded) {
                cout << "Course data loaded successfully.\n";
            }
        }

        // Options 2 and 3 require the data to be loaded.
        else if (choice == "2" || choice == "3") {
            if (!loaded) {
                cout << "Error: Please load the course data first.\n";
                continue;
            }

            // Option 2: Print sorted course list.
            if (choice == "2") {
                cout << "Here is a sample schedule:\n";
                tree.printList();
            }

            // Option 3: Search for an individual course.
            else {
                string number;

                cout << "What course do you want to know about? ";

                if (!getline(cin, number)) {
                    break;
                }

                printCourse(tree, number);
            }
        }

        // Handle invalid menu selections.
        else {
            cout << "Error: " << choice
                 << " is not a valid option.\n";
        }
    }

    cout << "Thank you for using the course planner!\n";

    return 0;
}
