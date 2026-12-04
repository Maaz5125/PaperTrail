#pragma once
#include <iostream>
#include <string>
#include "DataStructures.h"
#include "Document.h"
using namespace std;

struct Commit
{
	int id;                   
	Commit* parent1;          
	Commit* parent2;          
	int tick;                 
	int depth;               
	int refCount;            
	CircularQueue<LineOperation> ops;   // oldest first, read with get(i), never popped
	BloomFilter filter;                 // tokens of the doc as of this commit (5.7)

	Commit(int commitId, Commit* first, Commit* second, int commitTick) : id(commitId), parent1(first), parent2(second), tick(commitTick)
		{
		depth = 0;
		refCount = 0;
	}
};

/*
-> As dynamic array cant be created, the common result is required as a data holder for
the common ancestor and the commits that are ahead of each head.
*/
struct CommonResult
{
	Commit* ancestor = nullptr;        // nullptr if nothing is shared
	DynamicArray<int> firstAhead;      
	DynamicArray<int> secondAhead;     
};

// Owns every commit. A document only keeps a pointer to its head commit.
class CommitGraph
{
private:
	HashMap<int, Commit*> commits;     // CommitID -> commit
	int nextCommitId = 1;

	Commit* makeCommit(Commit* parent1, Commit* parent2, int tick)
	{
		Commit* commit = new Commit(nextCommitId, parent1, parent2, tick);
		if (!commits.insert(commit->id, commit))
		{
			delete commit;
			return nullptr;
		}
		nextCommitId++;

		if (parent1 != nullptr)
		{
			commit->depth = parent1->depth + 1;
			parent1->refCount++;
		}
		if (parent2 != nullptr)
		{
			if (parent2->depth + 1 > commit->depth)
			{
				commit->depth = parent2->depth + 1;
			}
			parent2->refCount++;
		}
		//start from the parent's filter, a merge ORs in the second parent
		if (parent1 != nullptr)
		{
			commit->filter = parent1->filter;
		}
		if (parent2 != nullptr)
		{
			commit->filter.merge_filter(parent2->filter);
		}
		return commit;
	}

	// Collects head and all its ancestors (through BOTH parents).
	// visited is the exact set, order lists each commit once.
	void collectAncestors(Commit* head, HashMap<int, bool>& visited, DynamicArray<Commit*>& order) const
	{
		if (head == nullptr)
		{
			return;
		}

		if (visited.find(head->id) != nullptr)
		{
			return;
		}

		visited.insert(head->id, true);
		order.push(head);

		collectAncestors(head->parent1, visited, order);
		collectAncestors(head->parent2, visited, order);
	}

	// Fills chain with the first-parent path from target back to the root,
	// so popping gives oldest first. Returns false if target is not on the
	// first-parent chain of head.
	bool buildChain(Commit* head, int targetId, Stack<Commit*>& chain) const
	{
		Commit* curr = head;

		while (curr != nullptr && curr -> id != targetId)
		{
			curr = curr->parent1;
		}

		if (curr == nullptr)
		{
			return false;
		}

		while (curr != nullptr)
		{
			chain.push(curr);
			curr = curr->parent1;
		}

		return true;
	}

	// Applies one stored op to a temporary document.
	bool applyOp(Document& doc, const LineOperation& op) const
	{
		if (op.type == "insert")
		{
			return doc.insertLine(op.lineId, op.anchorLineId, op.newText, op.newAuthor);
		}
		if (op.type == "edit")
		{
			return doc.editLine(op.lineId, op.oldText, op.newText, op.oldAuthor, op.newAuthor);
		}
		if (op.type == "delete")
		{
			return doc.deleteLine(op.lineId, op.prevLineId, op.oldText, op.oldAuthor);
		}
		return false;
	}

	// Prints one log line: id, tick, depth, op count, merged commit, authors.
	void printLogLine(const Commit* commit) const
	{
		if (commit == nullptr)
		{
			return;
		}

		cout << "c" << commit->id << " t=" << commit->tick << " depth " << commit->depth;

		if (commit->parent1 == nullptr)
		{
			cout << " root" << endl;
			return;
		}

		cout << " ops " << commit->ops.getCount();

		if (commit->parent2 != nullptr)
		{
			cout << " merges c" << commit->parent2->id;
		}

		DynamicArray<string> authors;
		collectAuthors(commit, authors);
		for (int i = 0; i < authors.getCount(); ++i)
		{
			if (i == 0)
			{
				cout << " authors ";
			}
			else
			{
				cout << ", ";
			}
			cout << authors[i];
		}
		cout << endl;
	}

	// Fills authors with each author in the commit's ops, without repeats.
	void collectAuthors(const Commit* commit, DynamicArray<string>& authors) const
	{
		if (commit == nullptr)
		{
			return;
		}

		for (int i = 0; i < commit->ops.getCount(); i++)
		{
			const LineOperation& op = commit->ops.get(i);
			// a delete op has no new author, only the old one
			const string& name = op.type == "delete" ? op.oldAuthor : op.newAuthor;

			bool found = false;
			for (int j = 0; j < authors.getCount(); j++)
			{
				if (authors[j] == name)
				{
					found = true;
					break;
				}
			}

			if (!found)
			{
				authors.push(name);
			}
		}
	}

public:
	CommitGraph() : nextCommitId(1) {}
	CommitGraph(const CommitGraph&) = delete;
	CommitGraph& operator=(const CommitGraph&) = delete;
	// HashMap cannot be looped over, so release every head before this is destroyed.

	// Returns the commit with this id, or nullptr.
	Commit* find(int commitId)
	{
		Commit** found = commits.find(commitId);
		if (found != nullptr)
		{
			return *found;
		}
		return nullptr;
	}

	// For a new document: commit with no parents and no ops, held by one head.
	Commit* createRoot(int tick)
	{
		Commit* root = makeCommit(nullptr, nullptr, tick);
		addHead(root);
		return root;
	}

	// For save: new child of head holding a copy of the staged ops. Moves the
	// head reference to the new commit and returns it. Does not clear the
	// document's queue and does not move the document's head pointer.
	Commit* save(Commit* head, const CircularQueue<LineOperation>& staged, int tick)
	{
		Commit* com = makeCommit(head, nullptr, tick);  // make commit auto sets comit-> depth
	if (com == nullptr)
	{
		return nullptr;
	}
		for (int i = 0; i < staged.getCount(); i++)
		{
			if (!com->ops.push(staged.get(i)))
			{
				commits.remove(com-> id);
				if (head != nullptr)
				{
					head -> refCount--;
				}
				delete com;
				return nullptr;
			}
		}
		com->refCount++;
		if (head != nullptr)
		{
			head->refCount--;
		}

		return com;
	}
	//addition made by ali
	Commit* mergeCommit(Commit* targetHead, Commit* incomingHead, const DynamicArray<LineOperation>& applied, int tick)
	{
		Commit* com = makeCommit(targetHead, incomingHead, tick); //depth + both parents' refCount++
		if (com == nullptr)
		{
			return nullptr;
		}
		for (int i = 0; i < applied.getCount(); i++)
		{
			if (!com->ops.push(applied[i]))
			{
				commits.remove(com->id);
				targetHead->refCount--;
				incomingHead->refCount--;
				delete com;
				return nullptr;
			}
		}
		com->refCount++;        //the target document's head now points here
		targetHead->refCount--; //and no longer points at the old head
		return com;
	}
	// A second document now points at this commit (used by fork).
	void addHead(Commit* commit)
	{
		if (commit != nullptr)
		{
			commit->refCount++;
		}
	}

	// Removes one reference. At 0 the commit is freed and its parents are
	// released too, cascading upward (use a Stack).
	void release(Commit* commit)
	{
		if (commit == nullptr)
		{
			return;
		}

		Stack<Commit*> pending; // to-do stack
		pending.push(commit);

		while (!pending.isEmpty())
		{
			Commit* current = nullptr;
			pending.peek(current);
			pending.pop();

			if (current == nullptr)
			{
				continue;
			}

			current->refCount--;
			if (current->refCount == 0)
			{
				if (current->parent1 != nullptr)
				{
					pending.push(current->parent1);
				}
				if (current->parent2 != nullptr)
				{
					pending.push(current->parent2);
				}

				commits.remove(current->id);
				delete current;
			}
		}
	}

	// log: walks parent1 from head to root, printing each commit.
	void printLog(const Commit* head) const
	{
		const Commit* current = head;
		while (current != nullptr)
		{
			printLogLine(current);
			current = current->parent1;
		}
	}

	// view: rebuilds the text at targetId in an empty document and prints it.
	// Prints the first-parent history error and returns false if not found.
	bool view(Commit* head, int targetId, const string& docName) const
	{
		Stack<Commit*> chain;
		if (!buildChain(head, targetId, chain))
		{
			cout << "error: c" << targetId << " is not in the first-parent history of " << docName << endl;
			return false;
		}
		Document temp;
		while (!chain.isEmpty())
		{
			Commit* current = nullptr;
			chain.peek(current);
			chain.pop();
			if (current == nullptr) continue;
			for (int i = 0; i < current->ops.getCount(); i++)
			{
				applyOp(temp , current-> ops.get(i));   //if pop(), destroys commit history somehow
				//curremt points straight to real commit in commit graph, so if called pop, removes that action from queue permanently
			}
		} 

		int lineCount = temp.getLineCount();
		cout << "view c" << targetId << " (read-only, " << lineCount;
		if (lineCount == 1)
		{
			cout << " line)" << endl;
		}
		else
		{
			cout << " lines)" << endl;
		}
		temp.print();
		return true;
	}

	// Finds the LCA (greatest depth, then lowest id) and the ahead lists.
	void findCommon(Commit* first, Commit* second, CommonResult& result) const
	{
		result.ancestor = nullptr;
		if (first == nullptr || second == nullptr)
		{
			return;
		}
		HashMap<int, bool>  visited1;
		DynamicArray<Commit*> ahead1;
		collectAncestors(first, visited1, ahead1);

		HashMap<int, bool>  visited2;
		DynamicArray<Commit*> ahead2;
		collectAncestors(second, visited2, ahead2);


	for (int i = 0; i < ahead1.getCount(); i++)
	{
		Commit* curr = ahead1[i];
		if (curr == nullptr)
		{
			continue;
		}

		if (visited2.find(curr->id) != nullptr)
		{
			if (result.ancestor == nullptr)
			{
				result.ancestor = curr;
			}
			else if (curr->depth > result.ancestor->depth)
			{
				result.ancestor = curr;
			}
			else if (curr->depth == result.ancestor->depth && curr->id < result.ancestor->id)
			{
				result.ancestor = curr;
			}
		}
		else
		{
			result.firstAhead.push(curr->id);
		}
	}

	if (result.ancestor == nullptr)
	{
		return;
	}

	for (int i = 0; i < ahead2.getCount(); i++)
	{
		Commit* curr = ahead2[i];
		if (curr == nullptr)
		{
			continue;
		}

		if (visited1.find(curr->id) == nullptr)
		{
			result.secondAhead.push(curr->id);
		}
	}
}	
};

//copy document lines

bool copyDocumentLines(Document& source, Document& target)
{
	int totalLines = source.getLineCount();
	int prevId = 0;

	for (int i = 1; i <= totalLines; i++)
	{
		LineNode* line = source.getLine(i);
		if (line == nullptr)
		{
			return false;
		}

		if (!target.insertLine(static_cast<int>(line->lineId), prevId, line->text, line->author))
		{
			return false;
		}

		prevId = static_cast<int>(line->lineId);
	}

	return true;
}

