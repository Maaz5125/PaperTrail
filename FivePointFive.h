#pragma once 

#pragma once
#include <iostream>
#include <string>
using namespace std;
#include "DataStructures.h"
#include "Document.h"

// One saved version. It stores the ops that were saved, not the text.
struct Commit
{
	int id;                   // c1, c2, ... never reused
	Commit* parent1;          // previous head (nullptr for a root commit)
	Commit* parent2;          // merged-in head (nullptr unless a merge commit)
	int tick;                 // time the commit was made
	int depth;                // root = 0, else 1 + larger parent depth
	int refCount;             // child commits + document heads pointing here
	CircularQueue<LineOperation> ops;   // oldest first, read with get(i), never popped
	// TODO (5.7): Bloom filter of this commit

	// Sets the fields. depth and refCount start at 0, ops starts empty.
	Commit(int commitId, Commit* first, Commit* second, int commitTick);
};

// Result of the common ancestor search.
struct CommonResult
{
	Commit* ancestor = nullptr;        // nullptr if nothing is shared
	DynamicArray<int> firstAhead;      // commit ids reached only from the first head
	DynamicArray<int> secondAhead;     // commit ids reached only from the second head
};

// Owns every commit. A document only keeps a pointer to its head commit.
class CommitGraph
{
private:
	HashMap<int, Commit*> commits;     // CommitID -> commit
	int nextCommitId = 1;

	// Allocates a commit, sets its depth, adds one reference to each parent
	// and puts it in the map. The caller sets up the head reference.
	Commit* makeCommit(Commit* parent1, Commit* parent2, int tick);

	// Collects head and all its ancestors (through BOTH parents).
	// visited is the exact set, order lists each commit once.
	void collectAncestors(Commit* head, HashMap<int, bool>& visited, DynamicArray<Commit*>& order) const;

	// Fills chain with the first-parent path from target back to the root,
	// so popping gives oldest first. Returns false if target is not on the
	// first-parent chain of head.
	bool buildChain(Commit* head, int targetId, Stack<Commit*>& chain) const;

	// Applies one stored op to a temporary document.
	bool applyOp(Document& doc, const LineOperation& op) const;

	// Prints one log line: id, tick, depth, op count, merged commit, authors.
	void printLogLine(const Commit* commit) const;

	// Fills authors with each author in the commit's ops, without repeats.
	void collectAuthors(const Commit* commit, DynamicArray<string>& authors) const;

public:
	CommitGraph() = default;
	CommitGraph(const CommitGraph&) = delete;
	CommitGraph& operator=(const CommitGraph&) = delete;
	// HashMap cannot be looped over, so release every head before this is destroyed.

	// Returns the commit with this id, or nullptr.
	Commit* find(int commitId);

	// For a new document: commit with no parents and no ops, held by one head.
	Commit* createRoot(int tick);

	// For save: new child of head holding a copy of the staged ops. Moves the
	// head reference to the new commit and returns it. Does not clear the
	// document's queue and does not move the document's head pointer.
	Commit* save(Commit* head, const CircularQueue<LineOperation>& staged, int tick);

	// A second document now points at this commit (used by fork).
	void addHead(Commit* commit);

	// Removes one reference. At 0 the commit is freed and its parents are
	// released too, cascading upward (use a Stack).
	void release(Commit* commit);

	// log: walks parent1 from head to root, printing each commit.
	void printLog(const Commit* head) const;

	// view: rebuilds the text at targetId in an empty document and prints it.
	// Prints the first-parent history error and returns false if not found.
	bool view(Commit* head, int targetId, const string& docName) const;

	// Finds the LCA (greatest depth, then lowest id) and the ahead lists.
	void findCommon(Commit* first, Commit* second, CommonResult& result) const;
};

// Fork helper: copies every line of source into the empty target, in order,
// keeping the same LineIDs and authors. Needs a way to read lines from a
// Document (add one in Document.h).
bool copyDocumentLines(Document& source, Document& target);
