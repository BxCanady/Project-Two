// ProjectTwo.cpp


#include <bits/stdc++.h>
#include <filesystem>
using namespace std;
namespace fs = std::filesystem;

// Struct to hold course information
struct Course {
    string code; // Unique course code
    string dept; // Department code
    string number; // Course number
    string title; // Course title
    vector<string> prereqs; // List of prerequisite course codes
};

// Function to trim whitespace from start and end of a string
static string trim(const string &s) {
    size_t a = 0, b = s.size();
    while (a < b && isspace((unsigned char)s[a])) ++a; // Trim start
    while (b > a && isspace((unsigned char)s[b-1])) --b; // Trim end
    return s.substr(a, b - a);
}

// Function to parse a CSV line into fields, handling quoted strings
static vector<string> parseCSVLine(const string &line) {
    vector<string> out; string cur; bool inQuotes = false;
    for (char c : line) {
        if (c == '"') { inQuotes = !inQuotes; continue; } // Toggle inQuotes on quote
        if (c == ',' && !inQuotes) { out.push_back(trim(cur)); cur.clear(); } // Split on comma if not in quotes
        else cur.push_back(c); // Accumulate character
    }
    out.push_back(trim(cur)); // Push last field
    return out;
}

// Function to split prerequisite fields into individual course codes
static vector<string> splitPrereqs(const string &field) {
    vector<string> out; string cur;
    for (char ch : field) {
        if (ch == ';' || ch == '|' || ch == '/' || isspace((unsigned char)ch) || ch == ',') {
            if (!trim(cur).empty()) out.push_back(trim(cur)); // Add current token if not empty
            cur.clear(); // Reset current token
        } else cur.push_back(ch); // Accumulate character
    }
    if (!trim(cur).empty()) out.push_back(trim(cur)); // Add last token
    return out;
}

// Function to split course code into department and number
static pair<string,string> splitCode(const string &raw) {
    string s = raw;
    // Replace hyphens with spaces for easier splitting
    for (auto &c : s) if (c == '-') c = ' ';
    size_t pos = string::npos;
    // Find first digit, assuming course number starts there
    for (size_t i = 0; i < s.size(); ++i) if (isdigit((unsigned char)s[i])) { pos = i; break; }
    if (pos == string::npos) { 
        // No digits found, entire string is department
        string dept = trim(s); 
        for (auto &c : dept) c = toupper((unsigned char)c); 
        return {dept, ""}; 
    }
    // Split into department and course number
    string dept = trim(s.substr(0, pos));
    string num = trim(s.substr(pos));
    for (auto &c : dept) c = toupper((unsigned char)c);
    // Remove whitespace from number
    num.erase(remove_if(num.begin(), num.end(), ::isspace), num.end());
    return {dept, num};
}

// Function to normalize course code into standard format
static string normalizeCode(const string &dept, const string &num) {
    string d = dept; for (auto &c : d) c = toupper((unsigned char)c);
    string n = num; n.erase(remove_if(n.begin(), n.end(), ::isspace), n.end());
    return d + n;
}

// Comparison function for alphanumeric course codes
static bool alnumLess(const string &a, const string &b) {
    auto pa = splitCode(a), pb = splitCode(b);
    if (pa.first != pb.first) return pa.first < pb.first; // Compare department
    string na = pa.second, nb = pb.second;
    string na1 = na, nb1 = nb;
    // Remove leading zeros for numeric comparison
    if (!na1.empty()) na1.erase(0, na1.find_first_not_of('0'));
    if (!nb1.empty()) nb1.erase(0, nb1.find_first_not_of('0'));
    // If both numeric parts are digits, compare numerically
    if (!na1.empty() && !nb1.empty() && all_of(na1.begin(), na1.end(), ::isdigit) && all_of(nb1.begin(), nb1.end(), ::isdigit)) {
        try { long long ia = stoll(na1), ib = stoll(nb1); if (ia != ib) return ia < ib; } catch(...) {}
    }
    // Fallback: lexicographical comparison
    return na < nb;
}

// Class to hold the catalog of courses
class Catalog {
public:
    bool loaded = false; // Indicates if data has been loaded
    unordered_map<string, Course> mapCourse; // Map of course code to Course object

    // Load course data from a CSV file
    bool loadFromFile(const string &filename) {
        ifstream ifs(filename);
        if (!ifs) return false; // Failed to open file
        mapCourse.clear();
        string line;
        while (getline(ifs, line)) {
            if (trim(line).empty()) continue; // Skip empty lines
            auto fields = parseCSVLine(line);
            if (fields.size() < 2) continue; // Not enough data
            string rawCode = fields[0];
            string title = fields[1];
            string prereqField = (fields.size() >= 3) ? fields[2] : "";
            auto sp = splitCode(rawCode);
            string dept = sp.first, number = sp.second;
            string code = normalizeCode(dept, number);
            if (code.empty()) { 
                string rc = trim(rawCode); 
                for (auto &c : rc) c = toupper((unsigned char)c); 
                code = rc; 
            }
            // Create Course object
            Course c; 
            c.code = code; 
            c.dept = dept; 
            c.number = number; 
            c.title = trim(title);
            // Parse prerequisites
            vector<string> rawPrereqs = splitPrereqs(prereqField);
            for (auto &r : rawPrereqs) {
                if (r.empty()) continue;
                auto sp2 = splitCode(r);
                string norm = normalizeCode(sp2.first, sp2.second);
                if (norm.empty()) {
                    string tmp = trim(r); 
                    tmp.erase(remove_if(tmp.begin(), tmp.end(), ::isspace), tmp.end());
                    if (!tmp.empty()) c.prereqs.push_back(tmp);
                } else c.prereqs.push_back(norm);
            }
            // Store course in map
            string key = c.code; for (auto &ch : key) ch = toupper((unsigned char)ch);
            mapCourse[key] = c;
        }
        loaded = true; // Mark data as loaded
        return true;
    }

    // Print list of CS and MATH courses in alphanumeric order
    void printCSMathList() {
        if (!loaded) { cout << "Error: data not loaded. Choose option 1 first.\n\n"; return; }
        vector<string> keys;
        for (auto &p : mapCourse) {
            auto sp = splitCode(p.second.code); string dept = sp.first;
            for (auto &c : dept) c = toupper((unsigned char)c);
            if (dept == "CS" || dept == "MATH") keys.push_back(p.second.code);
        }
        sort(keys.begin(), keys.end(), alnumLess);
        cout << "\nAlphanumeric list (CS & MATH):\n";
        for (auto &k : keys) cout << k << " - " << mapCourse[k].title << '\n';
        cout << '\n';
    }

    // Print course details and prerequisites
    void printCourseInfo() {
        if (!loaded) { cout << "Error: data not loaded. Choose option 1 first.\n\n"; return; }
        cout << "Enter course number (e.g., CS101 or 101): ";
        string input; getline(cin, input); input = trim(input);
        if (input.empty()) { cout << "Empty input.\n\n"; return; }
        auto sp = splitCode(input);
        string searchKey = normalizeCode(sp.first, sp.second);
        if (!searchKey.empty() && mapCourse.count(searchKey)) { printDetails(mapCourse[searchKey]); return; }
        bool hasLetters = false; for (char ch : input) if (isalpha((unsigned char)ch)) { hasLetters = true; break; }
        if (!hasLetters) {
            vector<Course> matches;
            for (auto &p : mapCourse) if (p.second.number == input || p.second.number == ("0"+input)) matches.push_back(p.second);
            if (matches.empty()) { cout << "No matches found for '" << input << "'.\n\n"; return; }
            if (matches.size() == 1) { printDetails(matches[0]); return; }
            cout << "Multiple matches:\n";
            for (size_t i = 0; i < matches.size(); ++i) cout << i+1 << ") " << matches[i].code << " - " << matches[i].title << '\n';
            cout << "Enter index to view (0 cancel): ";
            string sel; getline(cin, sel);
            int idx = 0; try { idx = stoi(sel); } catch(...) { idx = 0; }
            if (idx > 0 && idx <= (int)matches.size()) printDetails(matches[idx-1]); else cout << "Cancelled.\n\n";
            return;
        }
        string up = input; for (auto &c : up) c = toupper((unsigned char)c);
        vector<Course> matches;
        for (auto &p : mapCourse) {
            string codeUp = p.second.code; for (auto &c : codeUp) c = toupper((unsigned char)c);
            string titleUp = p.second.title; for (auto &c : titleUp) c = toupper((unsigned char)c);
            if (codeUp.find(up) != string::npos || titleUp.find(up) != string::npos) matches.push_back(p.second);
        }
        if (matches.empty()) { cout << "No matches found for '" << input << "'.\n\n"; return; }
        if (matches.size() == 1) { printDetails(matches[0]); return; }
        cout << "Multiple matches:\n";
        for (size_t i = 0; i < matches.size(); ++i) cout << i+1 << ") " << matches[i].code << " - " << matches[i].title << '\n';
        cout << "Enter index to view (0 cancel): ";
        string sel; getline(cin, sel); int idx = 0; try { idx = stoi(sel); } catch(...) { idx = 0; }
        if (idx > 0 && idx <= (int)matches.size()) printDetails(matches[idx-1]); else cout << "Cancelled.\n\n";
    }

private:
    // Helper to print course details and prerequisites
    void printDetails(const Course &c) {
        cout << "\nCourse: " << c.code << "\nTitle: " << c.title << "\n";
        if (c.prereqs.empty()) { cout << "Prerequisites: None listed\n\n"; return; }
        cout << "Prerequisites:\n";
        for (auto &pc : c.prereqs) {
            string key = pc; for (auto &ch : key) ch = toupper((unsigned char)ch);
            if (mapCourse.count(key)) cout << "  " << mapCourse.at(key).code << " - " << mapCourse.at(key).title << '\n';
            else cout << "  " << pc << " (title unknown)\n";
        }
        cout << '\n';
    }
};

// Function to find CSV files in current and parent directories up to maxLevels
static vector<fs::path> findCsvFiles(int maxLevels = 4) {
    vector<fs::path> found;
    fs::path cwd = fs::current_path(); // Starting point
    fs::path probe = cwd;
    for (int level = 0; level < maxLevels; ++level) {
        if (!fs::exists(probe) || !fs::is_directory(probe)) {
            if (probe.has_parent_path()) probe = probe.parent_path(); // Move up if not directory
            else break;
            continue;
        }
        try {
            // Search recursively within the directory
            for (auto &entry : fs::recursive_directory_iterator(probe)) {
                if (!entry.is_regular_file()) continue; // Skip non-files
                try {
                    if (entry.path().extension() == ".csv") found.push_back(entry.path()); // Add CSV files
                } catch(...) {}
            }
        } catch(...) {}
        if (probe.has_parent_path()) probe = probe.parent_path(); // Move up directory
        else break;
    }
    // Remove duplicates and sort the list
    sort(found.begin(), found.end());
    found.erase(unique(found.begin(), found.end()), found.end());
    return found;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    Catalog cat;
    while (true) {
        // Main menu loop
        cout << "------ Advising Assistance Program ------\n";
        cout << "1) Load the file data into the data structure\n";
        cout << "2) Print an alphanumeric list of all CS and MATH courses\n";
        cout << "3) Print the course title and prerequisites for a course\n";
        cout << "9) Exit the program\n";
        cout << "Choose an option: ";
        string opt;
        if (!getline(cin, opt)) break; // Exit on EOF
        opt = trim(opt);
        if (opt == "1") {
            // Option to load data from CSV
            cout << "Scanning for .csv files (current working directory = " << fs::current_path() << ")...\n";
            auto list = findCsvFiles(4); // Search for CSV files
            if (!list.empty()) {
                // Display found CSV files
                cout << "Found CSV files:\n";
                for (size_t i = 0; i < list.size(); ++i) cout << i+1 << ") " << list[i].string() << '\n';
                cout << "Enter number to load, or type a filename/path manually: ";
                string sel; getline(cin, sel); sel = trim(sel);
                string toLoad;
                if (!sel.empty() && all_of(sel.begin(), sel.end(), [](char c){ return isdigit((unsigned char)c) || isspace((unsigned char)c); })) {
                    int idx = 0;
                    try { idx = stoi(sel); } catch(...) { idx = 0; }
                    if (idx >= 1 && idx <= (int)list.size()) toLoad = list[idx-1].string(); // Select from list
                }
                if (toLoad.empty()) {
                    if (!sel.empty()) toLoad = sel; // Use manual input
                    else { cout << "No selection made. Cancelled.\n\n"; continue; }
                }
                cout << "Loading '" << toLoad << "'...\n";
                if (!cat.loadFromFile(toLoad)) cout << "Failed to open file: " << toLoad << "\n\n"; 
                else cout << "Loaded successfully. " << cat.mapCourse.size() << " courses stored.\n\n";
            } else {
                // No CSV files found, prompt for filename
                cout << "No CSV files found. Enter filename/path to load: ";
                string fname; getline(cin, fname); fname = trim(fname);
                if (fname.empty()) { cout << "No filename entered. Cancelled.\n\n"; continue; }
                if (!cat.loadFromFile(fname)) cout << "Failed to open file: " << fname << "\n\n"; 
                else cout << "Loaded successfully. " << cat.mapCourse.size() << " courses stored.\n\n";
            }
        } else if (opt == "2") {
            // Print list of CS and MATH courses
            cat.printCSMathList();
        } else if (opt == "3") {
            // Print course information
            cat.printCourseInfo();
        } else if (opt == "9") {
            // Exit program
            cout << "Exiting. Goodbye.\n";
            break;
        } else {
            // Invalid input
            cout << "Invalid option. Please enter 1, 2, 3, or 9.\n\n";
        }
    }
    return 0;
}