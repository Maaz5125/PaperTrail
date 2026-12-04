//5.9 embeds and cycle detection (DFS) - declarations only, bodies still to write
#pragma once
#include <iostream>
#include <string>
#include "DataStructures.h"
#include "Document.h"
#include "fivePointTwo.h"
using namespace std;

//=================== graph pieces (same shape as the 5.8 link graph) ===================

//one edge in an adjacency list: the doc on the other end + how many times it's referenced
struct GraphEdge
{
	int otherFileId = 0;//FileID at the other end of the edge
	int count = 0;//how many {{embed:x}} in the saved text point this way, edge is removed at 0
};

//an embed whose target isnt a live document yet (kept until it resolves)
struct UnresolvedRef
{
	string name;//target exactly as written inside {{embed:...}}
	int count = 0;//how many times the saved text has it
};

//one vertex per live document
struct GraphVertex
{
	int fileId = 0;//the document this vertex belongs to
	DynamicArray<GraphEdge> outgoing;//docs this one embeds, in the order first created
	DynamicArray<GraphEdge> incoming;//docs that embed this one (reverse view)
	DynamicArray<UnresolvedRef> unresolved;//embeds that dont point at a live doc yet
};

//one record of a tentative change so a failed save/merge can undo it
struct EmbedChange
{
	int fromId = 0;//source FileID
	int toId = 0;//target FileID (0 if it went to the unresolved list)
	string name;//target name, used when toId is 0
	int delta = 0;//+1 added, -1 removed
};

//directed graph of embeds: FileID -> vertex
class EmbedGraph
{
private:
	HashMap<int, GraphVertex*> vertices;//FileID -> vertex
	DynamicArray<int> vertexIds;//every FileID in the graph, since HashMap cant be looped over

	//index of the edge to otherId in list, or -1 if there isnt one
	int findEdge(const DynamicArray<GraphEdge>& list, int otherId) const {
		for (int i = 0;i < list.getCount(); i++) {
			if (list[i].otherFileId==otherId ) {
				return i;
			}

		}
		return -1;
	}

	//index of name in the unresolved list, or -1
	int findUnresolved(const DynamicArray<UnresolvedRef>& list, const string& name) const {
		for (int i = 0; i < list.getCount();i++) {
			if (list[i].name == name) {
				return i;
			}

		}
		return -1;
	}

public:
	EmbedGraph() = default;
	EmbedGraph(const EmbedGraph&) = delete;
	EmbedGraph& operator=(const EmbedGraph&) = delete;
	//frees every vertex
	~EmbedGraph()
	{
		for (int i = 0; i < vertexIds.getCount(); ++i)
		{
			delete getVertex(vertexIds[i]);
		}
	}

	//adds an empty vertex for a new/forked/restored doc
	bool addVertex(int fileId)
	{
		if (getVertex(fileId) != nullptr)
		{
			return false;//already in the graph
		}
		GraphVertex* vertex = new GraphVertex();
		vertex->fileId = fileId;
		vertices.insert(fileId, vertex);
		vertexIds.push(fileId);
		return true;
	}

	//vertex of this doc, or NULL
	GraphVertex* getVertex(int fileId) {
		GraphVertex** found = vertices.find(fileId);
		if (found != nullptr)
		{
			return *found;
		}
		return nullptr;
	}

	//count +1 on from->to, creates the edge (both lists) if new
	bool addEdge(int fromId, int toId)
	{
		GraphVertex* from = getVertex(fromId);
		GraphVertex* to = getVertex(toId);
		if (from == nullptr || to == nullptr)
		{
			return false;
		}

		int outIdx = findEdge(from->outgoing, toId);
		if (outIdx != -1){
			from->outgoing[outIdx].count++;
		}
		else{
			GraphEdge edge{toId, 1};
			if (!from->outgoing.push(edge)){
				return false;
			}
		}

		int inIdx = findEdge(to->incoming, fromId);
		if (inIdx != -1){
			to->incoming[inIdx].count++;
		}
		else{
			GraphEdge edge{fromId, 1};
			if (!to->incoming.push(edge)){
				return false;
			}
		}

		return true;
	}

	//count -1 on from->to, removes the edge from both lists at 0
bool removeEdge(int fromId, int toId)
{
	GraphVertex* from = getVertex(fromId);
	GraphVertex* to = getVertex(toId);
	if (from == nullptr || to == nullptr)
	{
		return false;
	}

	int outIdx = findEdge(from->outgoing, toId);
	if (outIdx == -1)
	{
		return false;
	}

	from->outgoing[outIdx].count--;
	if (from->outgoing[outIdx].count <= 0)
	{
		from->outgoing.removeAT(outIdx);
	}

	int inIdx = findEdge(to->incoming, fromId);
	if (inIdx != -1)
	{
		to->incoming[inIdx].count--;
		if (to->incoming[inIdx].count <= 0)
		{
			to->incoming.removeAT(inIdx);
		}
	}

	return true;
}

// copies every outgoing edge and unresolved entry of srcId onto newId (fork)
bool copyEdges(int srcId, int newId)
{
	GraphVertex* src = getVertex(srcId);
	GraphVertex* dest = getVertex(newId);
	if (src == nullptr || dest == nullptr)
	{
		return false;
	}

	for (int i = 0; i < src->outgoing.getCount(); i++)
	{
		int targetId = src->outgoing[i].otherFileId;
		int refCount = src->outgoing[i].count;
		for (int c = 0; c < refCount; c++)
		{
			if (!addEdge(newId, targetId))
			{
				return false;
			}
		}
	}

	for (int i = 0; i < src->unresolved.getCount(); i++)
	{
		const string& refName = src->unresolved[i].name;
		int refCount = src->unresolved[i].count;
		for (int c = 0; c < refCount; c++)
		{
			if (!addUnresolved(newId, refName))
			{
				return false;
			}
		}
	}

	return true;
}

// removes a doc (rm/emptybin): drops its edges from neighbours' lists, embeds that pointed at it become unresolved under targetName
void removeVertex(int fileId, const string& targetName)
{
	GraphVertex* v = getVertex(fileId);
	if (v == nullptr){
		return;
	}

	//Remove this doc from outgoing neighbours inc lists
	for (int i = 0; i < v->outgoing.getCount(); i++){
		GraphVertex* other = getVertex(v->outgoing[i].otherFileId);
		if (other != nullptr){
			int inIdx = findEdge(other->incoming, fileId);
			if (inIdx != -1){
				other->incoming.removeAT(inIdx);
			}
		}
	}

	//Docs that embedde hold unresolved refs under targetName
	for (int i = 0; i < v->incoming.getCount(); i++){
		int embedderId = v->incoming[i].otherFileId;
		int refCount = v->incoming[i].count;
		GraphVertex* embedder = getVertex(embedderId);
		if (embedder != nullptr){
			int outIdx = findEdge(embedder->outgoing, fileId);
			if (outIdx != -1){
				embedder->outgoing.removeAT(outIdx);
			}
			for (int c = 0; c < refCount; c++){
				addUnresolved(embedderId, targetName);
			}
		}
	}

	//Remove from map, vertexIds list, and free memory
	vertices.remove(fileId);
	for (int i = 0; i < vertexIds.getCount(); i++){
		if (vertexIds[i] == fileId){
			vertexIds.removeAT(i);
			break;
		}
	}

	delete v;
}

	//count +1 on an unresolved embed of fromId
	bool addUnresolved(int fromId, const string& name){
		GraphVertex* vertex = getVertex(fromId);
		if (vertex == nullptr)
		{
			return false;
		}
		int index = findUnresolved(vertex->unresolved, name);
		if (index != -1)
		{
			vertex->unresolved[index].count++;//seen before, just count it
			return true;
		}
		UnresolvedRef ref;
		ref.name = name;
		ref.count = 1;
		return vertex->unresolved.push(ref);
	}

	//count -1 on an unresolved embed, removed at 0
	bool removeUnresolved(int fromId, const string& name)
	{
		GraphVertex* vertex = getVertex(fromId);
		if (vertex == nullptr)
		{
			return false;
		}
		int index = findUnresolved(vertex->unresolved, name);
		if (index == -1)
		{
			return false;
		}
		vertex->unresolved[index].count--;
		if (vertex->unresolved[index].count == 0)
		{
			vertex->unresolved.removeAT(index);
		}
		return true;
	}

	//every FileID in the graph (for loops over all docs)
	const DynamicArray<int>& getVertexIds() const
	{
		return vertexIds;
	}
};

//=================== reading embeds out of text ===================

//fills names with every target written as {{embed:name}} in the text, repeats kept
void extractEmbeds(const string& text, DynamicArray<string>& names){
	string prefix = "{{embed:";
	int prefixLen = (int)prefix.size();
	int textLen = (int)text.size();
	for (int i = 0; i <= textLen - prefixLen; i++){
		if (text.substr(i, prefixLen) == prefix){
			size_t endPos = text.find("}}", i + prefixLen);
			if (endPos != string::npos && (int)endPos > i + prefixLen){
				string target = text.substr(i + prefixLen, (int)endPos - (i + prefixLen));
				names.push(target);
				i = (int)endPos + 1; // loop's i++ will move to endPos + 2
			}
		}
	}
}

//true if the text is exactly one embed line, name gets the target
bool isEmbedLine(const string& text, string& name)
{
	string start = "{{embed:";
	int length = (int)text.size();
	//needs "{{embed:" + at least 1 char + "}}"
	if (length < (int)start.size() + 3 || text.substr(0, start.size()) != start || text.substr(length - 2) != "}}")
	{
		return false;
	}
	name = text.substr(start.size(), length - start.size() - 2);
	return true;
}

//finds the doc an embed names: a plain name is in source's folder, /a/b.txt is absolute, NULL if not a live doc
Node* resolveEmbed(explorer& files, Node* source, const string& name){
	if (source == NULL){
		return NULL;
	}
	string path = name;
	if (name.size() > 0 && name[0] != '/'){
		path = files.joinPath(files.getPath(source->parent), name);//same folder as the source
	}
	Node* target = files.resolvePath(path);
	if (target == NULL || target->isFolder == true){
		return NULL;
	}
	return target;
}

//=================== cycle check (iterative DFS) ===================

//dry run: would u -> v make a cycle? u == v is a cycle; else DFS from v on outgoing edges with a Stack looking for u, path gets u v ... u when found
bool wouldCreateCycle(EmbedGraph& graph, int u, int v, DynamicArray<int>& path){
	while (!path.empty()){
		path.pop();
	}

	if (u == v){
		path.push(u);
		path.push(u);
		return true;
	}

	Stack<int> pending;
	HashMap<int, bool> visited;
	HashMap<int, int> parent;
	pending.push(v);
	visited.insert(v, true);

	while (!pending.isEmpty()){
		int curr = 0;
		pending.peek(curr);
		pending.pop();

		GraphVertex* currV = graph.getVertex(curr);
		if (currV == nullptr){
			continue;
		}

		for (int i = 0; i < currV->outgoing.getCount(); i++){
			int nextId = currV->outgoing[i].otherFileId;

			if (nextId == u){
				// Reconstructusing  Stack
				Stack<int> rev;
				rev.push(u);

				int trace = curr;
				while (trace != v){
					rev.push(trace);
					int* prev = parent.find(trace);
					if (prev == nullptr){
						break;
					}
					trace = *prev;
				}
				rev.push(v);

				//path is v ... u v, like "menu -> starters -> sauces -> menu"
				while (!rev.isEmpty()){
					int id = 0;
					rev.peek(id);
					rev.pop();
					path.push(id);
				}
				path.push(v);
				return true;
			}

			if (visited.find(nextId) == nullptr){
				visited.insert(nextId, true);
				parent.insert(nextId, curr);
				pending.push(nextId);
			}
		}
	}

	return false;
}
//FileID -> its node in the live tree, or NULL (searches the live docs)
Node* findDocNode(explorer& files, int fileId) {
		Node* root = files.resolvePath("/");//"/" is in the path table, gives the root
		if (root == nullptr){
			return nullptr;
		}

		Stack<Node*> pending;
		pending.push(root);

		while (!pending.isEmpty()){
			Node* curr = nullptr;
			pending.peek(curr);
			pending.pop();

			if (curr == nullptr){
				continue;
			}

			if (!curr->isFolder && curr->fileId == fileId){
				return curr;
			}

			if (curr->isFolder){
				for (int i = 0; i < curr->children.getCount(); i++){
					pending.push(curr->children[i]);
				}
			}
		}

		return nullptr;
}

//FileID -> doc name for printing
string nameOf(explorer& files, int fileId) {
	Node* node = findDocNode(files, fileId);
	if (node == nullptr){
		return "";
	}
	return node->name;
}

//prints the cycle on its own line with 2 leading spaces: "  menu.txt -> starters.txt -> sauces.txt -> menu.txt"
void printCycle(explorer& files, const DynamicArray<int>& path){
	cout << "  ";
	for (int i = 0; i < path.getCount(); i++){
		if (i > 0){
			cout << " -> ";
		}
		cout << nameOf(files, path[i]);
	}
	cout << endl;
}

//=================== the embed command ===================

//as <author> embed <name>: checks target, runs wouldCreateCycle, on a cycle prints "error: embed rejected, it would create a cycle" + the cycle and stages nothing, else stages InsertLine "{{embed:name}}" at the end
bool embedCommand(explorer& files, EmbedGraph& graph, Node* current, const string& author, const string& name){
	if (current == nullptr || current->isFolder || current->doc == nullptr){
		return false;
	}

	Node* target = resolveEmbed(files, current, name);
	if (target != nullptr){
		DynamicArray<int> cyclePath;
		if (wouldCreateCycle(graph, current->fileId, target->fileId, cyclePath)){
			cout << "error: embed rejected, it would create a cycle" << endl;
			printCycle(files, cyclePath);
			return false;
		}
	}

	int endLine = current->doc->getLineCount() + 1;
	return current->doc->stageInsert(endLine, "{{embed:" + name + "}}", author);
}
//=================== save and merge (saved-text rule) ===================

//for one op: embeds only in the old text are removed, embeds only in the new text are added (tentatively, each one cycle checked), changes are logged for rollback
bool applyEmbedOp(explorer& files, EmbedGraph& graph, Node* doc, const LineOperation& op, DynamicArray<EmbedChange>& changes, DynamicArray<int>& cyclePath){
	if (doc == nullptr){
		return false;
	}

	DynamicArray<string> oldNames;
	DynamicArray<string> newNames;
	extractEmbeds(op.oldText, oldNames);
	extractEmbeds(op.newText, newNames);

	// Cancel out embeds that stayed in both oldText and newText
	DynamicArray<bool> oldMatched;
	DynamicArray<bool> newMatched;
	for (int i = 0; i < oldNames.getCount(); i++){
		oldMatched.push(false);
	}
	for (int j = 0; j < newNames.getCount(); j++){
		newMatched.push(false);
	}

	for (int i = 0; i < oldNames.getCount(); i++){
		for (int j = 0; j < newNames.getCount(); j++){
			if (!newMatched[j] && oldNames[i] == newNames[j]){
				oldMatched[i] = true;
				newMatched[j] = true;
				break;
			}
		}
	}

	// 1. Remove embeds that were only in oldText
	for (int i = 0; i < oldNames.getCount(); i++){
		if (oldMatched[i]){
			continue;
		}

		const string& refName = oldNames[i];
		Node* target = resolveEmbed(files, doc, refName);
		if (target != nullptr && graph.removeEdge(doc->fileId, target->fileId)){
			changes.push(EmbedChange{doc->fileId, target->fileId, refName, -1});
		}
		else if (graph.removeUnresolved(doc->fileId, refName)){
			changes.push(EmbedChange{doc->fileId, 0, refName, -1});
		}
	}

	// add embeds that are only in newText
	for (int j = 0; j < newNames.getCount(); j++){
		if (newMatched[j]){
			continue;
		}

		const string& refName = newNames[j];
		Node* target = resolveEmbed(files, doc, refName);
		if (target != nullptr){
			graph.addVertex(target->fileId);//make sure both ends are in the graph (false if already there, fine)
			if (wouldCreateCycle(graph, doc->fileId, target->fileId, cyclePath)){
				return false;
			}
			if (!graph.addEdge(doc->fileId, target->fileId)){
				return false;
			}
			changes.push(EmbedChange{doc->fileId, target->fileId, refName, +1});
		}
		else{
			if (!graph.addUnresolved(doc->fileId, refName)){
				return false;
			}
			changes.push(EmbedChange{doc->fileId, 0, refName, +1});
		}
	}

	return true;
}

//undoes every logged change, newest first
void rollbackEmbeds(EmbedGraph& graph, const DynamicArray<EmbedChange>& changes){
	for (int i = changes.getCount() - 1; i >= 0; i--){
		const EmbedChange& ch = changes[i];
		if (ch.delta == +1){
			if (ch.toId != 0){
				graph.removeEdge(ch.fromId, ch.toId);
			}
			else{
				graph.removeUnresolved(ch.fromId, ch.name);
			}
		}else if (ch.delta == -1){
			if (ch.toId != 0){
				graph.addEdge(ch.fromId, ch.toId);
			}
			else{
				graph.addUnresolved(ch.fromId, ch.name);
			}
		}
	}
}

//prints the reject message for save or merge, + the cycle if there was one
void printRejected(explorer& files, const string& what, const DynamicArray<int>& cyclePath){
	if (cyclePath.getCount() > 0){
		cout << "error: " << what << " rejected, it would create an embed cycle" << endl;
		printCycle(files, cyclePath);
	}
	else{
		cout << "error: " << what << " failed" << endl;//not a cycle, something else went wrong
	}
}

//runs applyEmbedOp on every staged op before save; on a cycle rolls back, prints "error: save rejected, it would create an embed cycle" + the cycle, returns false so the doc stays staged
bool checkSaveEmbeds(explorer& files, EmbedGraph& graph, Node* doc, const CircularQueue<LineOperation>& ops){
	if (doc == nullptr){
		return false;
	}
	graph.addVertex(doc->fileId);//false if already there, fine

	DynamicArray<EmbedChange> changes;
	DynamicArray<int> cyclePath;
	for (int i = 0; i < ops.getCount(); i++){
		if (!applyEmbedOp(files, graph, doc, ops.get(i), changes, cyclePath)){
			rollbackEmbeds(graph, changes);//one failure undoes the whole save
			printRejected(files, "save", cyclePath);
			return false;
		}
	}
	return true;
}

//same as checkSaveEmbeds for the ops a merge applied; on a cycle prints "error: merge rejected, it would create an embed cycle" + the cycle and the merge is cancelled
bool checkMergeEmbeds(explorer& files, EmbedGraph& graph, Node* doc, const DynamicArray<LineOperation>& applied){
	if (doc == nullptr){
		return false;
	}
	graph.addVertex(doc->fileId);

	DynamicArray<EmbedChange> changes;
	DynamicArray<int> cyclePath;
	for (int i = 0; i < applied.getCount(); i++){
		if (!applyEmbedOp(files, graph, doc, applied[i], changes, cyclePath)){
			rollbackEmbeds(graph, changes);
			printRejected(files, "merge", cyclePath);
			return false;
		}
	}
	return true;
}

//=================== keeping the graph in sync ===================

//after new/fork/restore: scans every doc's unresolved list and turns entries that now match a live doc into edges
void resolvePending(explorer& files, EmbedGraph& graph){
	const DynamicArray<int>& ids = graph.getVertexIds();
	for (int i = 0; i < ids.getCount(); i++){
		int sourceId = ids[i];
		GraphVertex* source = graph.getVertex(sourceId);
		Node* sourceNode = findDocNode(files, sourceId);
		if (source == nullptr || sourceNode == nullptr){
			continue;//binned docs arent in the live tree, leave them alone
		}

		//go backwards so removing an entry doesnt skip the next one
		for (int j = source->unresolved.getCount() - 1; j >= 0; j--){
			string name = source->unresolved[j].name;//copy, the entry gets removed below
			int refCount = source->unresolved[j].count;
			Node* target = resolveEmbed(files, sourceNode, name);
			if (target == nullptr){
				continue;//still missing
			}
			graph.addVertex(target->fileId);
			for (int c = 0; c < refCount; c++){
				graph.removeUnresolved(sourceId, name);
				graph.addEdge(sourceId, target->fileId);
			}
		}
	}
}

//restore: rebuilds a doc's outgoing embeds from its saved text (its working text equals saved text, rm refuses staged docs)
void rescanDocument(explorer& files, EmbedGraph& graph, Node* doc){
	if (doc == nullptr || doc->isFolder || doc->doc == nullptr){
		return;
	}
	graph.addVertex(doc->fileId);

	for (int i = 1; i <= doc->doc->getLineCount(); i++){
		DynamicArray<string> names;
		extractEmbeds(doc->doc->getLine(i)->text, names);
		for (int j = 0; j < names.getCount(); j++){
			Node* target = resolveEmbed(files, doc, names[j]);
			if (target != nullptr){
				graph.addVertex(target->fileId);
				graph.addEdge(doc->fileId, target->fileId);
			}
			else{
				graph.addUnresolved(doc->fileId, names[j]);
			}
		}
	}
}

//=================== show with embeds ===================

//prints doc's lines without numbers, 4 spaces per level; a doc already being expanded prints "[embed cycle skipped]", stops past 8 levels
void expandEmbed(explorer& files, Node* doc, int level, HashMap<int, bool>& expanding){
	if (doc == nullptr || doc->doc == nullptr || level > 8){
		return;
	}
	string indent = "";
	for (int s = 0; s < level * 4; s++){
		indent += " ";
	}
	if (expanding.find(doc->fileId) != nullptr){
		cout << indent << "[embed cycle skipped]" << endl;//safety net, already being shown higher up
		return;
	}

	expanding.insert(doc->fileId, true);
	for (int i = 1; i <= doc->doc->getLineCount(); i++){
		LineNode* line = doc->doc->getLine(i);
		cout << indent << "[" << line->author << "] " << line->text << endl;
		string name;
		if (isEmbedLine(line->text, name)){
			expandEmbed(files, resolveEmbed(files, doc, name), level + 1, expanding);
		}
	}
	expanding.remove(doc->fileId);//done with it, a sibling embed may show it again
}

//show: prints the doc with line numbers, every embed line is followed by the embedded doc's lines
void showWithEmbeds(explorer& files, Node* doc){
	if (doc == nullptr || doc->doc == nullptr){
		return;
	}
	HashMap<int, bool> expanding;
	expanding.insert(doc->fileId, true);//the doc itself counts as being expanded

	for (int i = 1; i <= doc->doc->getLineCount(); i++){
		LineNode* line = doc->doc->getLine(i);
		cout << i << " [" << line->author << "] " << line->text << endl;
		string name;
		if (isEmbedLine(line->text, name)){
			expandEmbed(files, resolveEmbed(files, doc, name), 1, expanding);
		}
	}
}

//number of distinct docs this doc embeds (for a status line if needed)
int embedsOut(EmbedGraph& graph, int fileId)
{
	GraphVertex* vertex = graph.getVertex(fileId);
	if (vertex == nullptr)
	{
		return 0;
	}
	return vertex->outgoing.getCount();
}
