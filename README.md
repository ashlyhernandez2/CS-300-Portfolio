# CS 300: Data Structures and Algorithms – Portfolio

**Author:** Ashly Hernandez Arevalo
**Course:** CS 300 Data Structures and Algorithms, Southern New Hampshire University

## Contents

| File | What it is |
|------|------------|
| `ProjectOne_Runtime_Analysis.pdf` | Project One: pseudocode for a vector, hash table, and binary search tree, with a Big O runtime and memory analysis of each and my recommendation |
| `ProjectTwo.cpp` | Project Two: the working C++ advising program that loads the course file into a hash table and prints the Computer Science courses in alphanumeric order |

To run Project Two, compile `ProjectTwo.cpp` with any C++11 compiler (for example `g++ -std=c++11 ProjectTwo.cpp -o ProjectTwo`), run it, choose option 1, and enter the name of the course data file.

## Reflection

**What was the problem you were solving in the projects for this course?**

ABCU's Computer Science advisors needed a tool to help them when they meet with students. The program had to read the department's course catalog from a file, print every course in alphanumeric order, and show the title and prerequisites of any single course. In Project One I designed the program in pseudocode for three different data structures and analyzed which one would perform best. In Project Two I built the program in C++ using the structure I recommended.

**How did you approach the problem? Consider why data structures are important to understand.**

I started by designing before coding. I wrote pseudocode for loading the file, validating it, and printing the results with a vector, a hash table, and a binary search tree. Then I worked out the Big O cost of each one line by line. That analysis showed why data structures matter: the same program can be fast or slow depending only on how the data is stored. A vector has to scan the whole list to find a course, a hash table can jump straight to it in O(1) average time, and a binary search tree keeps everything sorted but can degrade to a linked list if the data arrives in order. I recommended the hash table because I assumed advisors would look up single courses more often than they print the whole list, and I used merge sort to print the sorted course list.

**How did you overcome any roadblocks you encountered while going through the activities or project?**

The hardest parts were the cases that are easy to overlook. In the hash table and binary search tree labs, removing an item was tricky: a removed hash table head node lives inside the vector and can't be deleted, and a tree node with two children has to be replaced by its in-order successor. I solved these by handling each case separately and testing each one, including writing a test that removed items in random order and checked the tree stayed correct after every step. I also found a bug in the provided starter code where bid amounts over $999 loaded as 0, because the CSV stored them with quotes and a comma. My instructor's feedback on Project One helped too: it pointed out a missing check for blank course numbers and a mistake in how I described the tree's sorted listing, which is O(n) no matter what shape the tree is.

**How has your work on this project expanded your approach to designing software and developing programs?**

I now plan the design and estimate its cost before writing code. Writing pseudocode first and comparing three structures on paper made Project Two much faster to build, because the hard decisions were already made. I also learned to state my assumptions openly. My recommendation depends on how advisors actually use the program, and saying so makes it clear when a different choice, like a tree, would be better.

**How has your work on this project evolved the way you write programs that are maintainable, readable, and adaptable?**

I now write code in small functions that each do one job, such as splitting a line, loading the file, sorting, and printing, so each part can be tested and reused on its own. My Project Two program validates the whole file before storing anything and reports every error with its line number, so bad data never reaches the advisors. The menu reads whole lines of input, so typing letters or an invalid number shows a clear message instead of crashing. I use consistent camelCase names and comment each function, and I free all memory the program allocates. Because the hash table grows automatically as it fills, the program would keep working if the course catalog grew from eight courses to thousands.
