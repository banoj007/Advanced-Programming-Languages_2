#include <bits/stdc++.h>
using namespace std;

const vector<string> DAYS = {"Mon","Tue","Wed","Thu","Fri","Sat","Sun"};
const vector<string> SHIFTS = {"Morning","Afternoon","Evening"};
const int SHIFT_CAPACITY = 3;   // Max per shift (set large to disable "full")
const int MIN_PER_SHIFT = 2;
const int MAX_DAYS = 5;         // Max days per employee per week

mt19937 rng(42); // fixed seed for reproducibility

struct Employee {
    string name;
    map<string, vector<string>> preferences;
    set<string> assignedDays;
    int daysCount = 0;

    Employee(string n){
        name = n;
        for (auto &d : DAYS) preferences[d] = {};
    }
    bool canWorkMore(){ return daysCount < MAX_DAYS; }
    bool isFreeOn(const string &day){ return assignedDays.find(day) == assignedDays.end(); }
    bool assign(const string &day){
        if (isFreeOn(day) && canWorkMore()){
            assignedDays.insert(day);
            daysCount++;
            return true;
        }
        return false;
    }
};

int dayIndex(const string &day){
    for (int i=0;i<DAYS.size();i++) if (DAYS[i]==day) return i;
    return -1;
}

vector<Employee> sampleEmployees(){
    vector<string> names = {"Alice","Bob","Charlie","Diana","Evan","Fay"};
    map<string, vector<string>> prefs = {
        {"Alice",   {"Morning","Morning","Morning","Afternoon","Morning","Evening","Morning"}},
        {"Bob",     {"Afternoon","Afternoon","Afternoon","Afternoon","Afternoon","Afternoon","Afternoon"}},
        {"Charlie", {"Evening","Evening","Evening","Evening","Evening","Evening","Evening"}},
        {"Diana",   {"Morning","Afternoon","Evening","Morning","Afternoon","Evening","Morning"}},
        {"Evan",    {"Morning","Morning","Afternoon","Afternoon","Evening","Morning","Afternoon"}},
        {"Fay",     {"Evening","Morning","Afternoon","Evening","Morning","Afternoon","Evening"}}
    };
    vector<Employee> list;
    for (auto &n : names){
        Employee e(n);
        for (int i=0;i<DAYS.size();i++){
            e.preferences[DAYS[i]].push_back(prefs[n][i]);
        }
        list.push_back(e);
    }
    return list;
}

map<string, map<string, vector<string>>> scheduleEmployees(vector<Employee> &employees){
    map<string, map<string, vector<string>>> schedule;
    for (auto &d : DAYS){
        for (auto &s : SHIFTS) schedule[d][s] = {};
    }

    // First pass: assign based on preferences
    for (auto &day : DAYS){
        for (auto &e : employees){
            if (!e.canWorkMore() || !e.isFreeOn(day)) continue;
            bool assigned = false;
            auto prefs = e.preferences[day];
            // Try preferences
            for (auto &p : prefs){
                if (schedule[day][p].size() < SHIFT_CAPACITY){
                    if (e.assign(day)){
                        schedule[day][p].push_back(e.name);
                        assigned = true; break;
                    }
                }
            }
            if (assigned) continue;
            // Try any shift
            for (auto &s : SHIFTS){
                if (schedule[day][s].size() < SHIFT_CAPACITY){
                    if (e.assign(day)){
                        schedule[day][s].push_back(e.name);
                        assigned = true; break;
                    }
                }
            }
            if (assigned) continue;
            // Conflict resolution: try next days
            if (e.canWorkMore()){
                for (int offset=1; offset<7 && !assigned; offset++){
                    string nextDay = DAYS[(dayIndex(day)+offset)%DAYS.size()];
                    if (!e.isFreeOn(nextDay)) continue;
                    auto nprefs = e.preferences[nextDay];
                    for (auto &p : nprefs){
                        if (schedule[nextDay][p].size() < SHIFT_CAPACITY){
                            if (e.assign(nextDay)){
                                schedule[nextDay][p].push_back(e.name);
                                assigned = true; break;
                            }
                        }
                    }
                    if (assigned) break;
                    for (auto &s : SHIFTS){
                        if (schedule[nextDay][s].size() < SHIFT_CAPACITY){
                            if (e.assign(nextDay)){
                                schedule[nextDay][s].push_back(e.name);
                                assigned = true; break;
                            }
                        }
                    }
                }
            }
        }
    }

    // Ensure minimum employees per shift
    for (auto &day : DAYS){
        for (auto &s : SHIFTS){
            while (schedule[day][s].size() < MIN_PER_SHIFT){
                vector<Employee*> eligible;
                for (auto &e : employees){
                    if (e.isFreeOn(day) && e.canWorkMore()) eligible.push_back(&e);
                }
                if (eligible.empty()){
                    cout << "WARNING: Not enough employees for " << s << " on " << day << "\n";
                    break;
                }
                Employee *pick = eligible[rng()%eligible.size()];
                pick->assign(day);
                schedule[day][s].push_back(pick->name);
            }
        }
    }

    return schedule;
}

void prettyPrint(map<string, map<string, vector<string>>> &schedule, vector<Employee> &employees){
    cout << "\nFinal Schedule:\n";
    for (auto &d : DAYS){
        cout << d << ":\n";
        for (auto &s : SHIFTS){
            auto &list = schedule[d][s];
            cout << "  " << s << " (" << list.size() << "): ";
            if (list.empty()) cout << "---";
            else {
                for (int i=0;i<list.size();i++){
                    cout << list[i];
                    if (i+1<list.size()) cout << ", ";
                }
            }
            cout << "\n";
        }
        cout << "\n";
    }
    cout << "Employee assignment counts:\n";
    for (auto &e : employees){
        vector<string> days(e.assignedDays.begin(), e.assignedDays.end());
        sort(days.begin(), days.end());
        cout << "  " << e.name << ": " << e.daysCount << " day(s) -> ";
        for (int i=0;i<days.size();i++){
            cout << days[i];
            if (i+1<days.size()) cout << ", ";
        }
        cout << "\n";
    }
}

int main(){
    cout << "Type 'sample' to use sample data, anything else for manual input: ";
    string mode; getline(cin, mode);
    vector<Employee> employees;
    if (mode=="sample" || mode=="Sample"){
        employees = sampleEmployees();
    } else {
        int n; 
        cout << "Enter number of employees: ";
        cin >> n; cin.ignore();
        for (int i=0;i<n;i++){
            cout << "Employee " << i+1 << " name: ";
            string name; getline(cin,name);
            Employee e(name);
            for (auto &d : DAYS){
                cout << "  " << name << " preference for " << d << " (comma separated ranked, or empty): ";
                string line; getline(cin,line);
                stringstream ss(line); string token;
                while (getline(ss, token, ',')){
                    token.erase(remove_if(token.begin(), token.end(), ::isspace), token.end());
                    if (!token.empty()){
                        token[0] = toupper(token[0]);
                        for (int j=1;j<token.size();j++) token[j]=tolower(token[j]);
                        if (find(SHIFTS.begin(),SHIFTS.end(),token)!=SHIFTS.end())
                            e.preferences[d].push_back(token);
                    }
                }
            }
            employees.push_back(e);
        }
    }
    auto schedule = scheduleEmployees(employees);
    prettyPrint(schedule, employees);
    return 0;
}
