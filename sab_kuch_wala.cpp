#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>
#include <set>
#include <ctime>
#include <random>
#include <numeric> // For iota

using namespace std;

// Structure to represent an undirected graph
struct Graph {
    int V;                   // Number of vertices
    vector<vector<int>> adj; // Adjacency list

    Graph(int V) : V(V), adj(V) {}

    // Add an edge to the graph
    void addEdge(int u, int v) {
        adj[u].push_back(v);
        adj[v].push_back(u);
    }
};

// Function to read a graph from an .mtx file and convert it into an adjacency list
Graph readGraphFromMtx(const string& filename) {
    ifstream infile(filename);
    if (!infile.is_open()) {
        cerr << "Error opening file: " << filename << endl;
        exit(EXIT_FAILURE);
    }

    string line;
    while (getline(infile, line)) {
        if (line[0] != '%') break; // Skip comment lines
    }

    int rows, cols, edges;
    stringstream ss(line);
    ss >> rows >> cols >> edges;

    Graph g(rows);

    int u, v;
    while (infile >> u >> v) {
        u--; v--; // Convert to 0-based index
        g.addEdge(u, v);
    }

    infile.close();
    return g;
}

// Function to calculate the neighborhood degree sum (a metric for better greedy selection)
int neighborhoodDegreeSum(const Graph& g, int node) {
    int sum = 0;
    for (int neighbor : g.adj[node]) {
        sum += g.adj[neighbor].size();
    }
    return sum;
}

// Fixed order MIS function
vector<int> findMisFixedOrder(const Graph& g) {
    int n = g.V;
    vector<int> degree(n);
    set<int> remainingNodes;

    // Calculate degree of each node
    for (int i = 0; i < n; ++i) {
        degree[i] = g.adj[i].size();
        remainingNodes.insert(i);
    }

    // Sort nodes by degree and neighborhood degree sum
    vector<int> sortedNodes(n);
    iota(sortedNodes.begin(), sortedNodes.end(), 0);
    sort(sortedNodes.begin(), sortedNodes.end(), [&](int a, int b) {
        if (degree[a] != degree[b])
            return degree[a] < degree[b];
        int scoreA = neighborhoodDegreeSum(g, a);
        int scoreB = neighborhoodDegreeSum(g, b);
        if (scoreA != scoreB)
            return scoreA < scoreB;
        return a < b;
    });
    

    vector<int> independentSet;

    // Greedy Phase: Selection based on degree and neighborhood degree sum
    for (int node : sortedNodes) {
        if (remainingNodes.find(node) == remainingNodes.end()) continue;

        independentSet.push_back(node);

        remainingNodes.erase(node);
        for (int neighbor : g.adj[node]) {
            remainingNodes.erase(neighbor);
        }
    }

    return independentSet;
}

// Randomized MIS function for dispersed and rooted configurations
vector<int> maximumIndependentSet(Graph &g, int numIterations, bool rooted = false, int root = -1) {
    vector<int> bestMIS;
    random_device rd;
    mt19937 gen(rd());

    for (int iter = 0; iter < numIterations; ++iter) {
        vector<bool> inMIS(g.V, false);
        vector<bool> visited(g.V, false);

        // Randomize vertices order
        vector<int> vertices(g.V);
        for (int i = 0; i < g.V; ++i) {
            vertices[i] = i;
        }

        // If rooted, push the root node first
        if (rooted && root >= 0 && root < g.V) {
            visited[root] = true;
            inMIS[root] = true; // Include the root in MIS
            // Mark all neighbors of the root as visited
            for (int v : g.adj[root]) {
                visited[v] = true;
            }
        }

        // Shuffle the vertices if not rooted or after including the root
        if (!rooted || (rooted && root >= 0 && root < g.V)) {
            shuffle(vertices.begin(), vertices.end(), gen);
        }

        // Improved greedy heuristic based on randomized vertex order
        for (int u : vertices) {
            if (!visited[u]) {
                bool canAddToMIS = true;
                for (int v : g.adj[u]) {
                    if (inMIS[v]) {
                        canAddToMIS = false;
                        break;
                    }
                }

                if (canAddToMIS) {
                    inMIS[u] = true; // Include vertex u in MIS
                    visited[u] = true;
                    for (int v : g.adj[u]) {
                        visited[v] = true; // Mark all neighbors as visited
                    }
                }
            }
        }

        // Collect the vertices in the independent set
        vector<int> mis;
        for (int i = 0; i < g.V; ++i) {
            if (inMIS[i]) {
                mis.push_back(i);
            }
        }

        // Update the best solution found
        if (mis.size() > bestMIS.size()) {
            bestMIS = mis;
        }
    }

    return bestMIS;
}

// Main function
int main() {
    string filename;
    int iteration;

    // Ask user for input file name
    cout << "Enter the path to the .mtx file: ";
    cin >> filename;

    // Parse the .mtx file and construct the graph
    Graph g = readGraphFromMtx(filename);

    // Ask the user for the configuration
    int configChoice;
    do{
    cout << "Select configuration:\n1. Rooted\n2. Dispersed\n3. Fixed order\n4. Exit\n";
    cin >> configChoice;

    int root = -1;
    if (configChoice == 1) { // Rooted
        cout << "Enter the root vertex (1 to " << g.V << "): ";
        cin >> root;
        root--; // Convert to 0-based index
        if (root < 0 || root >= g.V) {
            cerr << "Invalid root vertex." << endl;
            return EXIT_FAILURE;
        }
    }

    vector<int> mis;
    if (configChoice == 1) { // Rooted
        cout<<"Enter number of iterations :";
        cin>>iteration;
        mis = maximumIndependentSet(g, iteration, true, root);
    } else if (configChoice == 2) { // Dispersed
        cout<<"Enter number of iterations :";
        cin>>iteration;
        mis = maximumIndependentSet(g, iteration, false);
    } else if (configChoice == 3) { // Fixed order
        mis = findMisFixedOrder(g);
    } else {
        cerr << "Invalid configuration choice." << endl;
        return EXIT_FAILURE;
    }

    // Output the result
    
    for (int v : mis) {
        cout << v + 1 << " "; // Output in 1-based index
    }
    cout << endl;
    cout << "Maximum Independent Set (size = " << mis.size() << "):" << endl;
    }while (configChoice != 4);

    return 0;
}
