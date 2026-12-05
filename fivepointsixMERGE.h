#pragma once
#include <iostream>
#include "DataStructures.h"
#include "Document.h"
#include "fivePointTwo.h"
//#include "FivePointFive.h"
#include "Commit(5,5).h"
#include "fivePointNine.h"
using namespace std;
//here we go
struct mergeState
{
	Document* working = NULL;
	HashMap<int, LineOperation>* touched = NULL;
	HashMap<int, string> remembered;
	DynamicArray<LineOperation> applied;//ops for the merge commit
	int skipped = 0;
	int kept = 0;
	int noted = 0;
	istream* input = NULL;
};
bool mergeChecks(Node* inc, Node* target,const string& inName,const string& tgtName, CommitGraph& graph, CommonResult& result)
{
	if (inc == NULL) //1
	{
		cout << "error: " << inName << " does not exist" << endl;
		return false;
	}
	if (inc->isFolder == true)
	{
		cout << "error: " << inName << " is a folder, not a document" << endl;
		return false;
	}
	if (target == NULL)
	{
		cout << "error: " << tgtName << " does not exist" << endl;
		return false;
	}
	if (target->isFolder == true)
	{
		cout << "error: " << tgtName << " is a folder, not a document" << endl;
		return false;
	}
	//2
	if (inc == target)
	{
		cout << "error: a document cannot be merged into itself" << endl;
		return false;
	}
	//3
	if (inc->doc->getOperations().getCount() > 0)
	{
		cout << "error: " << inc->name << " has staged changes; save or discard first" << endl;
		return false;
	}
	if (target->doc->getOperations().getCount() > 0)
	{
		cout << "error: " << target->name << " has staged changes; save or discard first" << endl;
		return false;

	}
	//4
	graph.findCommon(target->head, inc->head, result);
	if (result.ancestor == NULL)
	{
		cout << "error: " << target->name << " and " << inc->name << " share no common ancestor" << endl;
		return false;
	}
	if (result.ancestor == inc->head)
	{
		cout << "already up to date" << endl;
		return false;

	}
	return true;
}

//push newest git first
void collectInc(Node* inc, CommonResult& res, Stack<Commit*>& incStack)
{
	HashMap<int, bool> onlyInc;
	for (int i = 0;i < res.secondAhead.getCount();++i)
	{
		onlyInc.insert(res.secondAhead[i], true);
	}
	Commit* temp = inc->head;
	while (temp != NULL && onlyInc.find(temp->id) != NULL)
	{
		incStack.push(temp);
		temp = temp->parent1; //1st parent
	}
}

bool onlyOnTarget(CommonResult& result, int commitID)
{
	for (int i = 0;i < result.firstAhead.getCount();++i)
	{
		if (result.firstAhead[i] == commitID)
		{
			return true; //if only in target
		}
	}
	return false;
}

void collectTouched(Node* targt, CommonResult& res, HashMap<int, LineOperation>& touched)
{
	Commit* temp = targt->head;
	while (temp != NULL && onlyOnTarget(res, temp->id) == true)
	{
		//last op 1st
		for (int i = temp->ops.getCount() - 1;i >= 0;--i)
		{
			const LineOperation& op = temp->ops.get(i);
			if (op.type == "edit" || op.type == "delete")
			{
				if (touched.find(op.lineId) == NULL)
				{
					touched.insert(op.lineId, op);
				}
			}
		}
		temp = temp->parent1;
	}
}
int lineNumberOf(LineNode* node) 
{
	//by walking up the avl parents
	int number = 1;
	if (node->left != NULL)
	{
		number += node->left->subTreeSize;
	}
	while (node->parent != NULL)
	{
		if (node->parent->right == node)
		{
			number++;
			if (node->parent->left != NULL)
			{
				number += node->parent->left->subTreeSize;
			}
		}
		node = node->parent;
	}
	return number;
}
//lineId of line above this one
int lineIdAbove(Document* doc, LineNode* node)
{
	int number = lineNumberOf(node);
	if (number == 1)
	{
		return 0;
	}
	return (int)doc->getLine(number - 1)->lineId;
}
int lastLineId(Document* doc)
{
	int count = doc->getLineCount();
	if (count == 0)
	{
		return 0;
	}
	return (int)doc->getLine(count)->lineId;
}
//applying edit and delete
void applyEdit(mergeState& st, const LineOperation& op)
{
	LineNode* node = st.working->findLine(op.lineId);
	LineOperation rec;
	rec.type = "edit";
	rec.lineId = op.lineId;
	rec.oldText = node->text;//from working copy, not the incoming op
	rec.oldAuthor = node->author;
	rec.newText = op.newText;
	rec.newAuthor = op.newAuthor;
	st.working->editLine(rec.lineId, rec.oldText, rec.newText, rec.oldAuthor, rec.newAuthor);
	st.applied.push(rec);
}
void applyDelete(mergeState& st, const LineOperation& op)//delete line from working copy, record line above it
{
	LineNode* node = st.working->findLine(op.lineId);
	LineOperation rec;
	rec.type = "delete";
	rec.lineId = op.lineId;
	rec.oldText = node->text;
	rec.oldAuthor = node->author;
	rec.prevLineId = lineIdAbove(st.working, node);
	st.working->deleteLine(rec.lineId, rec.prevLineId, rec.oldText, rec.oldAuthor);
	st.applied.push(rec);
}
bool resolveConflict(mergeState& st, const LineOperation& op, const string& kind)//temppppppppppppp
{
	string answer;
	string* rem = st.remembered.find(op.lineId);
	if (rem != NULL)
	{
		answer = *rem;   
	}
	else
	{
		LineNode* node = st.working->findLine(op.lineId); //what each side has right now
		string current = "(deleted)";
		if (node != NULL)
		{
			current = "\"" + node->text + "\"";
		}
		string incoming = "(deleted)";
		if (op.type == "edit")
		{
			incoming = "\"" + op.newText + "\"";
		}
		cout << "conflict on L" << op.lineId << " (" << kind << ")" << endl;
		cout << "  current : " << current << endl;
		cout << "  incoming: " << incoming << endl;
		cout << "choose keep or take (or abort): ";
		while (true)
		{
			if (!getline(*st.input, answer))
			{
				cout << endl;
				return false;   //input ran out mid merge, abort
			}
			if (answer.size() > 0 && answer[answer.size() - 1] == '\r')
			{
				answer.erase(answer.size() - 1);   //windows line ending in scripts
			}
			if (st.input != &cin)
			{
				cout << answer << endl;   //script answers are not typed, so show them
			}
			if (answer == "keep" || answer == "take" || answer == "abort")
			{
				break;
			}
			cout << "choose keep, take or abort: ";
		}
		if (answer == "abort")
		{
			return false;
		}
		st.remembered.insert(op.lineId, answer);
	}

	if (answer == "keep")
	{
		st.kept++;
		return true;
	}
	//take
	if (kind == "edit vs edit")
	{
		applyEdit(st, op);
	}
	else if (kind == "delete vs edit")
	{
		applyDelete(st, op);
	}
	else //edit vs delete: bring the line back with incoming's text
	{
		LineOperation* mine = st.touched->find(op.lineId);
		int anchor = mine->prevLineId;
		if (anchor != 0 && st.working->findLine(anchor) == NULL)
		{
			anchor = lastLineId(st.working);   //that line is gone too, at the end
		}
		LineOperation rec;
		rec.type = "insert";
		rec.lineId = op.lineId;
		rec.anchorLineId = anchor;
		rec.newText = op.newText;
		rec.newAuthor = op.newAuthor;
		st.working->insertLine(rec.lineId, rec.anchorLineId, rec.newText, rec.newAuthor);
		st.applied.push(rec);
	}
	return true;
}
bool replayInsert(mergeState& st, const LineOperation& op)
{
	if (st.working->findLine(op.lineId) != NULL)   //already there
	{
		st.skipped++;
		return true;
	}
	LineOperation rec = op;
	if (op.anchorLineId != 0 && st.working->findLine(op.anchorLineId) == NULL)
	{
		rec.anchorLineId = lastLineId(st.working); //anchor got deleted on the target, put it at the end instead
		cout << "note: L" << op.lineId << " appended at the end because its anchor L" << op.anchorLineId << " no longer exists" << endl;
		st.noted++;
	}
	st.working->insertLine(rec.lineId, rec.anchorLineId, rec.newText, rec.newAuthor);
	st.applied.push(rec);
	return true;
}
bool replayDelete(mergeState& st, const LineOperation& op)
{
	if (st.working->findLine(op.lineId) == NULL)   //already gone
	{
		st.skipped++;
		return true;
	}
	LineOperation* mine = st.touched->find(op.lineId);
	if (mine != NULL && mine->type == "edit")      //target edited what incoming deletes
	{
		return resolveConflict(st, op, "delete vs edit");
	}
	applyDelete(st, op);
	return true;
}

bool replayEdit(mergeState& st, const LineOperation& op)
{
	LineNode* node = st.working->findLine(op.lineId);
	LineOperation* mine = st.touched->find(op.lineId);
	if (node != NULL)
	{
		if (node->text == op.newText)   //already says that
		{
			st.skipped++;
			return true;
		}
		if (mine != NULL)               //both sides edited it
		{
			return resolveConflict(st, op, "edit vs edit");
		}
		applyEdit(st, op);
		return true;
	}
	//line is missing
	if (mine == NULL)
	{
		st.skipped++;
		return true;
	}
	return resolveConflict(st, op, "edit vs delete");   //target deleted what incoming edits
}

void merge(explorer& exp, const string& inName, const string& trgtName,
	CommitGraph& graph, EmbedGraph& embeds, istream& input, int tick)
{
	Node* inc = exp.resolvePath(inName);
	Node* target = exp.resolvePath(trgtName);
	CommonResult res;
	if (mergeChecks(inc, target, inName, trgtName, graph, res) == false)
	{
		return;
	}
	Stack<Commit*> incStack;
	collectInc(inc, res, incStack);
	//oldest on top
	HashMap<int, LineOperation> touched;
	collectTouched(target, res, touched);
	//lines del or edited are targeted
	Document* working = new Document();
	if (copyDocumentLines(*target->doc, *working) == false)
	{
		delete working;
		cout << "error: merge failed" << endl;
		return;
	}
	mergeState st;
	st.working = working;
	st.touched = &touched;
	st.input = &input;

	bool aborted = false;
	while (incStack.isEmpty() == false && aborted == false)
	{
		Commit* temp = NULL;
		incStack.peek(temp);
		incStack.pop();
		for (int i = 0; i < temp->ops.getCount(); ++i)
		{
			const LineOperation& op = temp->ops.get(i);   //get, never pop
			bool ok = true;
			if (op.type == "insert")
			{
				ok = replayInsert(st, op);
			}
			else if (op.type == "delete")
			{
				ok = replayDelete(st, op);
			}
			else if (op.type == "edit")
			{
				ok = replayEdit(st, op);
			}
			if (ok == false)
			{
				aborted = true;
				break;
			}
		}
	}
	if (aborted == true)
	{
		delete working;
		cout << "merge aborted, nothing changed" << endl;
		return;
	}
	if (working->getLineCount() > 5000)
	{
		delete working;
		cout << "error: merge would exceed 5000 lines; nothing changed" << endl;
		return;
	}
	DynamicArray<EmbedChange> changes;
	if (!checkMergeEmbeds(exp, embeds, target, st.applied, changes))
	{
		delete working;
		return;
	}

	Commit* com = graph.mergeCommit(target->head, inc->head, st.applied, tick);
	if (com == NULL)
	{
		rollbackEmbeds(embeds, changes);
		delete working;
		cout << "error: merge failed" << endl;
		return;
	}
	delete target->doc; //swap the working copy in as the target's text
	target->doc = working;
	target->head = com;
	target->lastModified = tick;
	cout << "merged " << inc->name << " into " << target->name << " as c" << com->id << ": "
		<< st.applied.getCount() << " applied, " << st.skipped << " skipped, "
		<< st.kept << " kept, " << st.noted << " noted" << endl;
}

