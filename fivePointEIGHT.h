#pragma once
#include <iostream>
#include "5.7.h"
#include "DataStructures.h"
#include "fivePointTwo.h"
using namespace std;
bool validLinkTrgt(explorer& exp, const string& inner) //checks inside [], like name or path
{
	if (inner.size() == 0)
	{
		return false;
	}
	if (inner[0] != '/') //means same folder..
	{
		if (inner == "." || inner == "..")
		{
			return false;
		}
		return exp.isValidName(inner);
	}
	//now, absolute, check every in betweener exists
	string txt = "";
	for (int i = 1;i <= inner.size();++i)
	{
		if (i < inner.size() && inner[i] != '/')
		{
			txt += inner[i];
			continue;
		}
		if (txt == "" || txt == "." || txt == ".."||exp.isValidName(txt) == false)
		{
			return false;
		}
		txt = "";
	}
	return true;
}

void findLinks(explorer& exp, const string& txt, DynamicArray<string>& out)
{
	const int n = static_cast<int>(txt.size());
	int i = 0;
	while (i + 1 < n)
	{
		if (txt[i] == '[' && txt[i + 1] == '[')
		{
			int close = -1;
			for (int j = i + 2; j + 1 < n; ++j)
			{
				if (txt[j] == ']' && txt[j + 1] == ']')
				{
					close = j;
					break;
				}
			}
			if (close == -1)
			{
				return;   //no closing ]] anywhere after this
			}
			string inner = txt.substr(i + 2, close - (i + 2));
			if (validLinkTrgt(exp, inner) == true)
			{
				out.push(inner);
			}
			i = close + 2;
		}
		else
		{
			++i;
		}
	}
}

struct linkEdge
{
	int fileID = 0;
	int count = 0;
};
struct unresolvedLink
{
	string fullPath;
	string written;
	int counter = 0;
};
//doc
struct linkVertex
{
	int fileID;
	DynamicArray<linkEdge> in;
	DynamicArray<linkEdge> out;
	DynamicArray<unresolvedLink> unresolved;
};

class docGraph
{
private:
	DynamicArray<linkVertex*> slots;
public:
	~docGraph()
	{
		for (int i = 0;i < slots.getCount();++i)
		{
			delete slots[i];
		}
	}
	linkVertex* addVertex(int f)
	{
		while (slots.getCount() <= f)
		{
			slots.push(NULL);
		}
		if (slots[f] == NULL)
		{
			slots[f] = new linkVertex();
			slots[f]->fileID = f;
		}
		return slots[f];
	}
	linkVertex* getVertex(int f)
	{
		if (f <= 0 || f>= slots.getCount())
		{
			return NULL;
		}
		return slots[f];
	}
	int slotCount()
	{
		return slots.getCount();
	}
	int findEdge(DynamicArray<linkEdge>& list, int fileId)
	{
		for (int i = 0; i < list.getCount(); ++i)
		{
			if (list[i].fileID == fileId)
			{
				return i;
			}
		}
		return -1;
	}
	int findUnresolved(linkVertex* v, const string& fullPath)
	{
		for (int i = 0; i < v->unresolved.getCount(); ++i)
		{
			if (v->unresolved[i].fullPath == fullPath)
			{
				return i;
			}
		}
		return -1;
	}
	string linkFullPath(explorer& exp, Node* source, const string& written)
	{
		if (written[0] == '/')
		{
			return written;   //already absolute
		}
		return exp.joinPath(exp.getPath(source->parent), written);
	}
	void bumpEdge(DynamicArray<linkEdge>& list, int id, int delta)
	{
		int idx = findEdge(list, id);
		if (idx == -1)
		{
			if (delta > 0)
			{
				linkEdge e;
				e.fileID = id;
				e.count = delta;
				list.push(e);   //new edges go at the end: first created order
			}
			return;
		}
		list[idx].count += delta;
		if (list[idx].count <= 0)
		{
			list.removeAT(idx);
		}
	}

	void bumpUnresolved(linkVertex* v, const string& full, const string& written, int delta)
	{
		int idx = findUnresolved(v, full);
		if (idx == -1)
		{
			if (delta > 0)
			{
				unresolvedLink u;
				u.fullPath = full;
				u.written = written;
				u.counter = delta;
				v->unresolved.push(u);
			}
			return;
		}
		v->unresolved[idx].counter += delta;
		if (v->unresolved[idx].counter <= 0)
		{
			v->unresolved.removeAT(idx);
		}
	}
	void changeLink(explorer& exp, Node* source, const string& written, int delta)
	{
		linkVertex* src = getVertex(source->fileId);
		if (src == NULL)
		{
			return;   //source nit live
		}
		string full = linkFullPath(exp, source, written);
		Node* temp = exp.resolvePath(full);   //full is absolute...currFolder don matter

		if (temp != NULL && temp->isFolder == false && getVertex(temp->fileId) != NULL)
		{
			bumpEdge(src->out, temp->fileId, delta);
			bumpEdge(getVertex(temp->fileId)->in, source->fileId, delta);
		}
		else
		{
			bumpUnresolved(src, full, written, delta);   //missing
		}
	}
	void heal(const string& newPath, int newId)
	{
		linkVertex* target = getVertex(newId);
		for (int f = 1; f < slots.getCount(); ++f)
		{
			linkVertex* v = slots[f];
			if (v == NULL)
			{
				continue;
			}
			//backwards, so removing an entry doesnt skip the next one
			for (int i = v->unresolved.getCount() - 1; i >= 0; --i)
			{
				if (v->unresolved[i].fullPath == newPath)
				{
					int c = v->unresolved[i].counter;
					v->unresolved.removeAT(i);
					bumpEdge(v->out, newId, c);
					bumpEdge(target->in, v->fileID, c);
				}
			}
		}
	}
	void removeVertex(int id)
	{
		if (getVertex(id) != NULL)
		{
			delete slots[id];
			slots[id] = NULL;
		}
	}
};
void changeAllLinks(docGraph& graph, explorer& exp, Node* source, const string& text, int delta)
{
	DynamicArray<string> targets;
	findLinks(exp, text, targets);
	for (int i = 0; i < targets.getCount(); ++i)
	{
		graph.changeLink(exp, source, targets[i], delta);
	}
}
void applySavedOps(docGraph& graph, explorer& exp, Node* source, const CircularQueue<LineOperation>& ops)
{
	for (int i = 0; i < ops.getCount(); ++i)
	{
		const LineOperation& op = ops.get(i);
		if (op.type == "insert")
		{
			changeAllLinks(graph, exp, source, op.newText, +1);
		}
		else if (op.type == "delete")
		{
			changeAllLinks(graph, exp, source, op.oldText, -1);
		}
		else if (op.type == "edit")
		{
			//new links first so a link that stays never hits 0 and keeps its place
			changeAllLinks(graph, exp, source, op.newText, +1);
			changeAllLinks(graph, exp, source, op.oldText, -1);
		}
	}
}
void changeWholeText(docGraph& graph, explorer& exp, Node* doc, int delta)
{
	int lines = doc->doc->getLineCount();
	for (int i = 1; i <= lines; ++i)
	{
		changeAllLinks(graph, exp, doc, doc->doc->getLine(i)->text, delta);
	}
}
void documentAppeared(docGraph& graph, explorer& exp, Node* doc)
{
	graph.addVertex(doc->fileId);
	graph.heal(exp.getPath(doc), doc->fileId);   //links others had waiting for it
	changeWholeText(graph, exp, doc, +1);        //its own links
}

void documentRemoved(docGraph& graph, explorer& exp, Node* doc)
{
	linkVertex* x = graph.getVertex(doc->fileId);
	if (x == NULL)
	{
		return;
	}
	string oldPath = exp.getPath(doc);
for (int i = 0; i < x->out.getCount(); ++i)
	{
		linkVertex* t = graph.getVertex(x->out[i].fileID);
		if (t != NULL && t != x)
		{
			graph.bumpEdge(t->in, x->fileID, -t->in[graph.findEdge(t->in, x->fileID)].count);
		}
	}
	//links to me... they become unresolved again, same count
	for (int i = 0; i < x->in.getCount(); ++i)
	{
		linkVertex* s = graph.getVertex(x->in[i].fileID);
		if (s == NULL || s == x)
		{
			continue;
		}
		int idx = graph.findEdge(s->out, x->fileID);
		int c = s->out[idx].count;
		s->out.removeAT(idx);
		Node* sNode = exp.findFile(s->fileID);
		string written = oldPath;
		if (sNode != NULL && sNode->parent == doc->parent)
		{
			written = doc->name;
		}
		graph.bumpUnresolved(s, oldPath, written, c);
	}
	graph.removeVertex(doc->fileId);
}
//print go brr

string displayName(explorer& exp, Node* doc)
{
	if (doc->parent == exp.getCurrFolder())
	{
		return doc->name;
	}
	return exp.getPath(doc);
}
void backlinks(docGraph& graph, explorer& exp)
{
	Node* cur = exp.getOpenedDoc();
	if (cur == NULL)
	{
		cout << "error: no document is open" << endl;
		return;
	}
	linkVertex* v = graph.getVertex(cur->fileId);
	if (v == NULL)
	{
		return;
	}
	for (int i = 0; i < v->in.getCount(); ++i)
	{
		Node* temp = exp.findFile(v->in[i].fileID);
		if (temp != NULL)
		{
			cout << displayName(exp, temp) << endl;
		}
	}
}
struct bfsItem
{
	int fileId = 0;
	int dist = 0;
};
void related(docGraph& graph, explorer& exp, int h)
{
	Node* cur = exp.getOpenedDoc();
	if (cur == NULL)
	{
		cout << "error: no document is open" << endl;
		return;
	}
	if (graph.getVertex(cur->fileId) == NULL)
	{
		return;
	}
	int size = graph.slotCount();
	bool* seen = new bool[size];
	for (int i = 0; i < size; ++i)
	{
		seen[i] = false;
	}
	CircularQueue<bfsItem> q;
	bfsItem start;
	start.fileId = cur->fileId;
	start.dist = 0;
	q.push(start);
	seen[cur->fileId] = true;
	bfsItem item;
	while (q.pop(item))
	{
		if (item.dist > 0)   
		{
			Node* temp = exp.findFile(item.fileId);
			if (temp != NULL)
			{
				cout << item.dist << " " << displayName(exp, temp) << endl;
			}
		}
		if (item.dist == h)
		{
			continue;  
		}
		linkVertex* v = graph.getVertex(item.fileId);
		for (int i = 0; i < v->out.getCount(); ++i)
		{
			int next = v->out[i].fileID;
			if (seen[next] == false)
			{
				seen[next] = true;   //mark when queued, so nothing gets queued twice
				bfsItem nextItem;
				nextItem.fileId = next;
				nextItem.dist = item.dist + 1;
				q.push(nextItem);
			}
		}
	}
	delete[] seen;
}


void broken(docGraph& graph, explorer& exp, const string& kind)
{
	for (int f = 1; f < graph.slotCount(); ++f)
	{
		linkVertex* v = graph.getVertex(f);
		Node* temp = exp.findFile(f);
		if (v == NULL || temp == NULL)
		{
			continue;
		}
		for (int i = 0; i < v->unresolved.getCount(); ++i)
		{
			cout << displayName(exp, temp) << " -> " << v->unresolved[i].written << " (" << kind << ")" << endl;
		}
	}
}
void orphans(docGraph& graph, explorer& exp)
{
	for (int f = 1; f < graph.slotCount(); ++f)
	{
		linkVertex* v = graph.getVertex(f);
		Node* temp = exp.findFile(f);
		if (v != NULL && temp != NULL && v->in.getCount() == 0)
		{
			cout << displayName(exp, temp) << endl;
		}
	}
}
