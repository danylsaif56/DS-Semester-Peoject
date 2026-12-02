#ifndef CONSTANTS_H
#define CONSTANTS_H

// Shared constants for the whole LegalMate project.
// Both partners include this one header. Do not define these anywhere else.

const int INITIAL_CAPACITY = 10;   // starting size of the document repository
const int HASH_TABLE_SIZE  = 53;   // prime number of buckets (used by Daniyal's hash table)
const int MIN_SHARED_TAGS  = 2;    // tags two documents must share to get a graph edge

#endif
