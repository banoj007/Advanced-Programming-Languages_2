#!/usr/bin/env python
# coding: utf-8

# In[2]:


import random
from collections import defaultdict, deque

DAYS = ["Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"]
SHIFTS = ["Morning", "Afternoon", "Evening"]
MAX_PER_SHIFT = 3   # <-- change as desired; set large to disable "full" constraint
MIN_PER_SHIFT = 2
SEED = 42
random.seed(SEED)

class Employee:
    def __init__(self, name):
        self.name = name
        self.assigned_days = set()   # days (strings) employee assigned
        self.days_count = 0
        # preferences: dict day->list of ranked preferences (strings)
        self.preferences = {d: [] for d in DAYS}

    def can_work_more(self):
        return self.days_count < 5

    def is_free_on(self, day):
        return day not in self.assigned_days

    def assign(self, day):
        if self.is_free_on(day) and self.can_work_more():
            self.assigned_days.add(day)
            self.days_count += 1
            return True
        return False

def input_employees_interactive():
    n = int(input("Enter number of employees: ").strip())
    employees = []
    print("Enter shift preferences for each day. Options:", ", ".join(SHIFTS))
    print("You can enter a single preference (Morning) or ranked preferences comma-separated (Morning,Evening,Afternoon).")
    for i in range(n):
        name = input(f"\nEmployee {i+1} name: ").strip()
        emp = Employee(name)
        for day in DAYS:
            pref = input(f"  {name} - preference for {day}: ").strip()
            if not pref:
                emp.preferences[day] = []
            else:
                # normalize and split
                ranks = [p.strip().capitalize() for p in pref.split(",") if p.strip()]
                # validate
                ranks = [r for r in ranks if r in SHIFTS]
                if not ranks:
                    ranks = []
                emp.preferences[day] = ranks
        employees.append(emp)
    return employees

def sample_employees():
    # sample data for demo/testing
    names = ["Alice","Bob","Charlie","Diana","Evan","Fay"]
    prefs = {
        # sample: each employee prefers Morning most days, etc.
        "Alice": ["Morning","Morning","Morning","Afternoon","Morning","Evening","Morning"],
        "Bob":   ["Afternoon","Afternoon","Afternoon","Afternoon","Afternoon","Afternoon","Afternoon"],
        "Charlie":["Evening","Evening","Evening","Evening","Evening","Evening","Evening"],
        "Diana": ["Morning","Afternoon","Evening","Morning","Afternoon","Evening","Morning"],
        "Evan":  ["Morning","Morning","Afternoon","Afternoon","Evening","Morning","Afternoon"],
        "Fay":   ["Evening","Morning","Afternoon","Evening","Morning","Afternoon","Evening"],
    }
    employees = []
    for n in names:
        e = Employee(n)
        for i, d in enumerate(DAYS):
            # for sample, put single preference as ranked list length 1
            e.preferences[d] = [prefs[n][i]]
        employees.append(e)
    return employees

def pretty_print_schedule(schedule):
    print("\nFinal schedule (Day -> Shift -> [employees])\n")
    for day in DAYS:
        print(f"{day}:")
        for shift in SHIFTS:
            names = schedule[day][shift]
            print(f"  {shift} ({len(names)}): {', '.join(names) if names else '---'}")
        print()

def schedule_employees(employees):
    # schedule: day -> shift -> list of names
    schedule = {d: {s: [] for s in SHIFTS} for d in DAYS}

    # map name->employee for convenience
    emp_by_name = {e.name: e for e in employees}
    # 1) First pass: attempt to assign each employee per day to highest-ranked preferred shift
    for day in DAYS:
        # iterate employees in a round-robin order to reduce bias
        for e in employees:
            if not e.can_work_more() or not e.is_free_on(day):
                continue
            prefs = e.preferences.get(day, [])
            assigned = False
            # try each ranked preference first
            for p in prefs:
                if p not in SHIFTS:
                    continue
                if len(schedule[day][p]) < MAX_PER_SHIFT:
                    if e.assign(day):
                        schedule[day][p].append(e.name)
                        assigned = True
                        break
            if assigned:
                continue
            # if couldn't assign to preferred (either no prefs or full), try any other shift same day
            for s in SHIFTS:
                if len(schedule[day][s]) < MAX_PER_SHIFT:
                    if e.assign(day):
                        schedule[day][s].append(e.name)
                        assigned = True
                        break
            if assigned:
                continue
            # if still couldn't assign (all shifts full OR e reached 5 days), try next day (conflict resolution)
            # we try up to 6 more days (wrap-around) looking for a day with capacity
            if not assigned and e.can_work_more():
                for offset in range(1, 7):
                    next_day = DAYS[(DAYS.index(day) + offset) % len(DAYS)]
                    if not e.is_free_on(next_day):
                        continue
                    for p in e.preferences.get(next_day, SHIFTS):
                        if len(schedule[next_day][p]) < MAX_PER_SHIFT:
                            if e.assign(next_day):
                                schedule[next_day][p].append(e.name)
                                assigned = True
                                break
                    if assigned:
                        break
                    # try any shift next_day
                    for s in SHIFTS:
                        if len(schedule[next_day][s]) < MAX_PER_SHIFT:
                            if e.assign(next_day):
                                schedule[next_day][s].append(e.name)
                                assigned = True
                                break
                    if assigned:
                        break
            # if still not assigned, leave unassigned for now

    # 2) Ensure MIN_PER_SHIFT employees per shift per day
    # If fewer than MIN_PER_SHIFT, randomly assign eligible employees (not assigned that day and can work more)
    all_names = [e.name for e in employees]
    for day in DAYS:
        for shift in SHIFTS:
            while len(schedule[day][shift]) < MIN_PER_SHIFT:
                # find eligible: not assigned that day, can work more
                eligible = [e for e in employees if e.is_free_on(day) and e.can_work_more()]
                if not eligible:
                    # cannot satisfy minimum for this shift: break and warn
                    print(f"WARNING: Unable to fill {MIN_PER_SHIFT} employees for {shift} on {day}. Not enough eligible employees.")
                    break
                pick = random.choice(eligible)
                pick.assign(day)
                schedule[day][shift].append(pick.name)

    return schedule

def main():
    mode = input("Type 'sample' to use sample data, anything else for interactive input: ").strip().lower()
    if mode == "sample":
        employees = sample_employees()
    else:
        employees = input_employees_interactive()

    schedule = schedule_employees(employees)
    pretty_print_schedule(schedule)

    # Optionally print summary statistics per employee:
    print("Employee assignment counts:")
    for e in employees:
        print(f"  {e.name}: {e.days_count} day(s) -> {sorted(list(e.assigned_days))}")

if __name__ == "__main__":
    main()


# In[ ]:




