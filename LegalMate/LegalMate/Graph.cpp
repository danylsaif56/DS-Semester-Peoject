#include "Graph.h"
#include <iostream>

using namespace std;

static const int GRAPH_INITIAL_CAPACITY = 16;

Graph::Graph()
{
    capacity = GRAPH_INITIAL_CAPACITY;
    vertexTotal = 0;
    vertices = new GraphVertex[capacity];
}

Graph::~Graph()
{
    for (int i = 0; i < vertexTotal; i++)
    {
        AdjNode* node = vertices[i].head;
        while (node != nullptr)
        {
            AdjNode* next = node->next;
            delete node;
            node = next;
        }
    }
    delete[] vertices;
}

int Graph::indexOf(int id) const
{
    for (int i = 0; i < vertexTotal; i++)
    {
        if (vertices[i].documentId == id)
        {
            return i;
        }
    }
    return -1;
}

void Graph::grow()
{
    int newCapacity = capacity * 2;
    GraphVertex* bigger = new GraphVertex[newCapacity];
    for (int i = 0; i < vertexTotal; i++)
    {
        bigger[i] = vertices[i];        // copies the head pointers; the nodes stay where they are
    }
    delete[] vertices;
    vertices = bigger;
    capacity = newCapacity;
}

bool Graph::addVertex(int id)
{
    if (indexOf(id) != -1)
    {
        return false;
    }
    if (vertexTotal == capacity)
    {
        grow();
    }
    vertices[vertexTotal].documentId = id;
    vertices[vertexTotal].head = nullptr;
    vertexTotal++;
    return true;
}

bool Graph::hasVertex(int id) const
{
    return indexOf(id) != -1;
}

int Graph::vertexCount() const
{
    return vertexTotal;
}

int Graph::edgeCount() const
{
    int endpoints = 0;                  // every edge is stored twice
    for (int i = 0; i < vertexTotal; i++)
    {
        for (const AdjNode* node = vertices[i].head; node != nullptr; node = node->next)
        {
            endpoints++;
        }
    }
    return endpoints / 2;
}

// Adds 'toId' to the neighbour list of the vertex at 'fromIndex' (at the end of the list).
bool Graph::addHalfEdge(int fromIndex, int toId, int weight)
{
    AdjNode* last = nullptr;
    for (AdjNode* node = vertices[fromIndex].head; node != nullptr; node = node->next)
    {
        if (node->documentId == toId)
        {
            return false;               // duplicate edge
        }
        last = node;
    }

    AdjNode* fresh = new AdjNode;
    fresh->documentId = toId;
    fresh->weight = weight;
    fresh->next = nullptr;
    if (last == nullptr)
    {
        vertices[fromIndex].head = fresh;
    }
    else
    {
        last->next = fresh;
    }
    return true;
}

bool Graph::removeHalfEdge(int fromIndex, int toId)
{
    AdjNode* previous = nullptr;
    AdjNode* current = vertices[fromIndex].head;
    while (current != nullptr && current->documentId != toId)
    {
        previous = current;
        current = current->next;
    }
    if (current == nullptr)
    {
        return false;
    }
    if (previous == nullptr)
    {
        vertices[fromIndex].head = current->next;
    }
    else
    {
        previous->next = current->next;
    }
    delete current;
    return true;
}

bool Graph::addEdge(int a, int b, int weight)
{
    if (a == b || weight < 1)
    {
        return false;
    }
    int ia = indexOf(a);
    int ib = indexOf(b);
    if (ia == -1 || ib == -1)
    {
        return false;
    }
    if (!addHalfEdge(ia, b, weight))
    {
        return false;                   // already connected
    }
    addHalfEdge(ib, a, weight);         // undirected: store it in both lists
    return true;
}

bool Graph::removeEdge(int a, int b)
{
    int ia = indexOf(a);
    int ib = indexOf(b);
    if (ia == -1 || ib == -1 || a == b)
    {
        return false;
    }
    if (!removeHalfEdge(ia, b))
    {
        return false;
    }
    removeHalfEdge(ib, a);
    return true;
}

bool Graph::removeVertex(int id)
{
    int index = indexOf(id);
    if (index == -1)
    {
        return false;
    }

    // 1) Remove this ID from every neighbour's list, and free our own list.
    AdjNode* node = vertices[index].head;
    while (node != nullptr)
    {
        int neighbourIndex = indexOf(node->documentId);
        if (neighbourIndex != -1)
        {
            removeHalfEdge(neighbourIndex, id);
        }
        AdjNode* next = node->next;
        delete node;
        node = next;
    }

    // 2) Close the gap in the vertex array.
    for (int i = index; i < vertexTotal - 1; i++)
    {
        vertices[i] = vertices[i + 1];
    }
    vertexTotal--;
    return true;
}

// true if (weightA, idA) must come before (weightB, idB)
static bool ranksBefore(int weightA, int idA, int weightB, int idB)
{
    if (weightA != weightB)
    {
        return weightA > weightB;
    }
    return idA < idB;
}

int Graph::getRankedNeighbours(int id, int* ids, int* weights, int maxSize) const
{
    int index = indexOf(id);
    if (index == -1 || ids == nullptr || weights == nullptr || maxSize <= 0)
    {
        return 0;
    }

    // Insertion sort straight into the output arrays; if they are full, the
    // lowest-ranked neighbour falls off the end.
    int count = 0;
    for (const AdjNode* node = vertices[index].head; node != nullptr; node = node->next)
    {
        int position = count;
        while (position > 0 && ranksBefore(node->weight, node->documentId, weights[position - 1], ids[position - 1]))
        {
            position--;
        }
        if (position >= maxSize)
        {
            continue;                   // ranks below everything we can keep
        }

        int last = (count < maxSize) ? count : maxSize - 1;
        for (int k = last; k > position; k--)
        {
            ids[k] = ids[k - 1];
            weights[k] = weights[k - 1];
        }
        ids[position] = node->documentId;
        weights[position] = node->weight;
        if (count < maxSize)
        {
            count++;
        }
    }
    return count;
}

void Graph::displayNeighbours(int id) const
{
    int index = indexOf(id);
    if (index == -1)
    {
        cout << "Document " << id << " is not in the graph." << endl;
        return;
    }

    int* ids = new int[vertexTotal];
    int* weights = new int[vertexTotal];
    int n = getRankedNeighbours(id, ids, weights, vertexTotal);

    if (n == 0)
    {
        cout << "Document " << id << " has no related documents." << endl;
    }
    else
    {
        cout << "Document " << id << " is related to:";
        for (int i = 0; i < n; i++)
        {
            cout << " " << ids[i] << " (" << weights[i] << " shared tag" << (weights[i] == 1 ? "" : "s") << ")";
            if (i < n - 1)
            {
                cout << ",";
            }
        }
        cout << endl;
    }
    delete[] ids;
    delete[] weights;
}

// Breadth-first search with a hand-made queue (a plain array plus two indexes).
int Graph::bfs(int startId, int* order, int maxSize) const
{
    int start = indexOf(startId);
    if (start == -1 || order == nullptr || maxSize <= 0)
    {
        return 0;
    }

    bool* visited = new bool[vertexTotal];
    int* queue = new int[vertexTotal];          // holds vertex indexes
    for (int i = 0; i < vertexTotal; i++)
    {
        visited[i] = false;
    }

    int front = 0;
    int back = 0;
    int count = 0;
    queue[back++] = start;
    visited[start] = true;                      // mark when queued, so no vertex is queued twice

    while (front < back)
    {
        int current = queue[front++];
        if (count < maxSize)
        {
            order[count] = vertices[current].documentId;
            count++;
        }
        for (const AdjNode* node = vertices[current].head; node != nullptr; node = node->next)
        {
            int next = indexOf(node->documentId);
            if (next != -1 && !visited[next])
            {
                visited[next] = true;
                queue[back++] = next;
            }
        }
    }

    delete[] visited;
    delete[] queue;
    return count;
}

void Graph::dfsVisit(int index, bool* visited, int* order, int& count, int maxSize) const
{
    visited[index] = true;
    if (count < maxSize)
    {
        order[count] = vertices[index].documentId;
        count++;
    }
    for (const AdjNode* node = vertices[index].head; node != nullptr; node = node->next)
    {
        int next = indexOf(node->documentId);
        if (next != -1 && !visited[next])
        {
            dfsVisit(next, visited, order, count, maxSize);
        }
    }
}

int Graph::dfs(int startId, int* order, int maxSize) const
{
    int start = indexOf(startId);
    if (start == -1 || order == nullptr || maxSize <= 0)
    {
        return 0;
    }

    bool* visited = new bool[vertexTotal];
    for (int i = 0; i < vertexTotal; i++)
    {
        visited[i] = false;
    }
    int count = 0;
    dfsVisit(start, visited, order, count, maxSize);
    delete[] visited;
    return count;
}

static void printOrder(const char* name, int startId, const int* order, int n)
{
    cout << name << " from " << startId << ":";
    for (int i = 0; i < n; i++)
    {
        cout << (i == 0 ? " " : " -> ") << order[i];
    }
    cout << endl;
}

void Graph::displayBfs(int startId) const
{
    if (!hasVertex(startId))
    {
        cout << "Document " << startId << " is not in the graph." << endl;
        return;
    }
    int* order = new int[vertexTotal];
    int n = bfs(startId, order, vertexTotal);
    printOrder("BFS", startId, order, n);
    delete[] order;
}

void Graph::displayDfs(int startId) const
{
    if (!hasVertex(startId))
    {
        cout << "Document " << startId << " is not in the graph." << endl;
        return;
    }
    int* order = new int[vertexTotal];
    int n = dfs(startId, order, vertexTotal);
    printOrder("DFS", startId, order, n);
    delete[] order;
}
