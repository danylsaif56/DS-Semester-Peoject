#ifndef GRAPH_H
#define GRAPH_H

// Undirected weighted graph of related documents, stored as adjacency lists.
// A vertex is a document ID; an edge's weight is the number of shared tags.
class Graph
{
private:
    struct AdjNode
    {
        int documentId;
        int weight;                 // number of shared tags
        AdjNode* next;
    };

    struct GraphVertex
    {
        int documentId;
        AdjNode* head;              // this vertex's neighbours
    };

    GraphVertex* vertices;          // dynamic array, grows when full
    int vertexTotal;
    int capacity;

    int indexOf(int id) const;                          // position in 'vertices', or -1
    void grow();
    bool addHalfEdge(int fromIndex, int toId, int weight);
    bool removeHalfEdge(int fromIndex, int toId);
    void dfsVisit(int index, bool* visited, int* order, int& count, int maxSize) const;

public:
    Graph();
    ~Graph();

    // The graph owns its nodes, so copying is not allowed.
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    bool addVertex(int id);                         // false if it already exists
    bool hasVertex(int id) const;
    int  vertexCount() const;
    int  edgeCount() const;

    // False for a self-edge, a duplicate edge, a weight below 1 or an unknown vertex.
    bool addEdge(int a, int b, int weight);
    bool removeEdge(int a, int b);                  // false if there is no such edge
    bool removeVertex(int id);                      // also removes every edge that touches it

    // Fills both arrays with the neighbours of 'id', highest weight first
    // (equal weights: smaller ID first, so the order is always the same).
    // Returns how many were written (at most maxSize).
    int getRankedNeighbours(int id, int* ids, int* weights, int maxSize) const;

    void displayNeighbours(int id) const;

    // Traversals: write the visited IDs into 'order' (at most maxSize); return how many.
    // Only vertices reachable from 'startId' are visited, each exactly once.
    int bfs(int startId, int* order, int maxSize) const;
    int dfs(int startId, int* order, int maxSize) const;
    void displayBfs(int startId) const;
    void displayDfs(int startId) const;
};

#endif
