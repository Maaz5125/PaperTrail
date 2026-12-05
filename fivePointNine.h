//embeds and cycle checks
#pragma once
#include <iostream>
#include <string>
#include "DataStructures.h"
#include "Document.h"
#include "fivePointTwo.h"
using namespace std;

//embed graph

//stores a linked document and its count
struct GraphEdge
{
	int otherFileId = 0;//file id at the other end
	int count = 0;//number of saved embeds to this document
};

//an embed with a missing target
struct UnresolvedRef
{
	string name;//target name as written
	int count = 0;//number of saved embeds with this target
};

//one vertex for each live document
struct GraphVertex
{
	int fileId = 0;//file id for this vertex
	DynamicArray<GraphEdge> outgoing;//documents this one embeds in order
	DynamicArray<GraphEdge> incoming;//documents that embed this one
	DynamicArray<UnresolvedRef> unresolved;//embeds waiting for a target
};

//stores one change so it can be undone
struct EmbedChange
{
	int fromId = 0;//source file id
	int toId = 0;//target file id or zero if unresolved
	string name;//target name used when unresolved
	int delta = 0;//one for an addition and negative one for a removal
};

//stores embed edges by file id
class EmbedGraph
{
private:
	HashMap<int, GraphVertex*> vertices;//finds a vertex by file id
	DynamicArray<int> vertexIds;//keeps the file ids for looping through the graph

	//finds the edge index or returns negative one
	int findEdge(const DynamicArray<GraphEdge>& list, int otherId) const {
		for (int i = 0;i < list.getCount(); i++) {
			if (list[i].otherFileId==otherId ) {
				return i;
			}

		}
		return -1;
	}

	//finds the unresolved entry or returns negative one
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

	//adds an empty vertex for a live document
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

	//returns the vertex or null
	GraphVertex* getVertex(int fileId) {
		GraphVertex** found = vertices.find(fileId);
		if (found != nullptr)
		{
			return *found;
		}
		return nullptr;
	}

	//adds one reference to both edge lists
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

	//removes the edge from both lists when the count reaches zero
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

//copies outgoing edges and unresolved embeds for a fork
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

//removes a vertex and keeps its incoming embeds unresolved
void removeVertex(int fileId)
{
	GraphVertex* v = getVertex(fileId);
	if (v == nullptr){
		return;
	}

	//removes this document from the incoming lists of its targets
	for (int i = 0; i < v->outgoing.getCount(); i++){
		GraphVertex* other = getVertex(v->outgoing[i].otherFileId);
		if (other != nullptr){
			int inIdx = findEdge(other->incoming, fileId);
			if (inIdx != -1){
				other->incoming.removeAT(inIdx);
			}
		}
	}

	//removes this document from the outgoing lists of its sources
	for (int i = 0; i < v->incoming.getCount(); i++){
		int embedderId = v->incoming[i].otherFileId;
		GraphVertex* embedder = getVertex(embedderId);
		if (embedder != nullptr){
			int outIdx = findEdge(embedder->outgoing, fileId);
			if (outIdx != -1){
				embedder->outgoing.removeAT(outIdx);
			}
		}
	}

	//removes the vertex and frees its memory
	vertices.remove(fileId);
	for (int i = 0; i < vertexIds.getCount(); i++){
		if (vertexIds[i] == fileId){
			vertexIds.removeAT(i);
			break;
		}
	}

	delete v;
}

	//adds one unresolved reference
	bool addUnresolved(int fromId, const string& name){
		GraphVertex* vertex = getVertex(fromId);
		if (vertex == nullptr)
		{
			return false;
		}
		int index = findUnresolved(vertex->unresolved, name);
		if (index != -1)
		{
			vertex->unresolved[index].count++;//increases the count for an existing target
			return true;
		}
		UnresolvedRef ref;
		ref.name = name;
		ref.count = 1;
		return vertex->unresolved.push(ref);
	}

	//removes the unresolved entry when its count reaches zero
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

	//returns all file ids in the graph
	const DynamicArray<int>& getVertexIds() const
	{
		return vertexIds;
	}
};

//reading embeds from text

//reads all embed targets and keeps repeats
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
				i = (int)endPos + 1; //skips past the closing braces
			}
		}
	}
}

//checks for a single embed line and reads its target
bool isEmbedLine(const string& text, string& name)
{
	string start = "{{embed:";
	int length = (int)text.size();
	//checks for an embed with a target name
	if (length < (int)start.size() + 3 || text.substr(0, start.size()) != start || text.substr(length - 2) != "}}")
	{
		return false;
	}
	name = text.substr(start.size(), length - start.size() - 2);
	return true;
}

//resolves a name from the source folder or an absolute path
Node* resolveEmbed(explorer& files, Node* source, const string& name){
	if (source == NULL){
		return NULL;
	}
	string path = name;
	if (name.size() > 0 && name[0] != '/'){
		path = files.joinPath(files.getPath(source->parent), name);//uses the same folder as the source
	}
	Node* target = files.resolvePath(path);
	if (target == NULL || target->isFolder == true){
		return NULL;
	}
	return target;
}

//cycle check with a stack

//checks if the target can reach the source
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
				//rebuilds the path with a stack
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

				//closes the path by adding the target again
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
//finds a document by file id in the live tree
Node* findDocNode(explorer& files, int fileId) {
		Node* root = files.resolvePath("/");//starts the search at the root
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

//gets the document name for printing
string nameOf(explorer& files, int fileId) {
	Node* node = findDocNode(files, fileId);
	if (node == nullptr){
		return "";
	}
	return node->name;
}

//prints the cycle with two leading spaces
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

//embed command

//checks for a cycle before staging the embed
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
//save and merge checks

//checks embed changes and records them so they can be undone
bool applyEmbedOp(explorer& files, EmbedGraph& graph, Node* doc, const LineOperation& op, DynamicArray<EmbedChange>& changes, DynamicArray<int>& cyclePath){
	if (doc == nullptr){
		return false;
	}

	DynamicArray<string> oldNames;
	DynamicArray<string> newNames;
	extractEmbeds(op.oldText, oldNames);
	extractEmbeds(op.newText, newNames);

	//skips embeds that appear in both versions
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

	//removes embeds only in the old text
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

	//adds embeds only in the new text
	for (int j = 0; j < newNames.getCount(); j++){
		if (newMatched[j]){
			continue;
		}

		const string& refName = newNames[j];
		Node* target = resolveEmbed(files, doc, refName);
		if (target != nullptr){
			graph.addVertex(target->fileId);//makes sure the target has a vertex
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

//undoes changes from newest to oldest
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

//prints the error and the cycle if there is one
void printRejected(explorer& files, const string& what, const DynamicArray<int>& cyclePath){
	if (cyclePath.getCount() > 0){
		cout << "error: " << what << " rejected, it would create an embed cycle" << endl;
		printCycle(files, cyclePath);
	}
	else{
		cout << "error: " << what << " failed" << endl;//prints a general error when there is no cycle
	}
}

//checks staged embeds before saving
bool checkSaveEmbeds(explorer& files, EmbedGraph& graph, Node* doc,
	const CircularQueue<LineOperation>& ops, DynamicArray<EmbedChange>& changes){
	if (doc == nullptr){
		return false;
	}
	graph.addVertex(doc->fileId);//makes sure the source has a vertex

	DynamicArray<int> cyclePath;
	for (int i = 0; i < ops.getCount(); i++){
		if (!applyEmbedOp(files, graph, doc, ops.get(i), changes, cyclePath)){
			rollbackEmbeds(graph, changes);//undoes all embed changes if the save fails
			printRejected(files, "save", cyclePath);
			return false;
		}
	}
	return true;
}

//checks the embeds added or removed by a merge
bool checkMergeEmbeds(explorer& files, EmbedGraph& graph, Node* doc,
	const DynamicArray<LineOperation>& applied, DynamicArray<EmbedChange>& changes){
	if (doc == nullptr){
		return false;
	}
	graph.addVertex(doc->fileId);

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

//keeping the graph up to date

//keeps incoming embeds under the names they were saved with
void removeEmbedDocument(explorer& files, EmbedGraph& graph, const CommitGraph& history, Node* doc)
{
	GraphVertex* vertex = graph.getVertex(doc->fileId);
	if (vertex == nullptr)
	{
		return;
	}

	for (int i = 0; i < vertex->incoming.getCount(); ++i)
	{
		Node* source = findDocNode(files, vertex->incoming[i].otherFileId);
		if (source == nullptr)
		{
			continue;
		}

		Document saved;
		Document* text = source->doc;
		if (!text->getOperations().empty())
		{
			//use the saved text if the source has staged edits
			if (!history.rebuildDocument(source->head, source->head->id, saved))
			{
				continue;
			}
			text = &saved;
		}

		for (int line = 1; line <= text->getLineCount(); ++line)
		{
			DynamicArray<string> names;
			extractEmbeds(text->getLine(line)->text, names);
			for (int j = 0; j < names.getCount(); ++j)
			{
				if (resolveEmbed(files, source, names[j]) == doc)
				{
					graph.addUnresolved(source->fileId, names[j]);
				}
			}
		}
	}
	graph.removeVertex(doc->fileId);
}

//resolves missing targets when documents appear
void resolvePending(explorer& files, EmbedGraph& graph){
	const DynamicArray<int>& ids = graph.getVertexIds();
	for (int i = 0; i < ids.getCount(); i++){
		int sourceId = ids[i];
		GraphVertex* source = graph.getVertex(sourceId);
		Node* sourceNode = findDocNode(files, sourceId);
		if (source == nullptr || sourceNode == nullptr){
			continue;//skips documents that are not live
		}

		//loops backwards because entries can be removed
		for (int j = source->unresolved.getCount() - 1; j >= 0; j--){
			string name = source->unresolved[j].name;//copies the name before removing the entry
			int refCount = source->unresolved[j].count;
			Node* target = resolveEmbed(files, sourceNode, name);
			if (target == nullptr){
				continue;//target is still missing
			}
			graph.addVertex(target->fileId);
			//leave the embed unresolved if it would make a cycle
			DynamicArray<int> cyclePath;
			if (wouldCreateCycle(graph, sourceId, target->fileId, cyclePath))
			{
				continue;
			}
			for (int c = 0; c < refCount; c++){
				graph.removeUnresolved(sourceId, name);
				graph.addEdge(sourceId, target->fileId);
			}
		}
	}
}

//rebuilds outgoing embeds from the saved text after restore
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
			DynamicArray<int> cyclePath;
			if (target != nullptr && !wouldCreateCycle(graph, doc->fileId, target->fileId, cyclePath)){
				graph.addVertex(target->fileId);
				graph.addEdge(doc->fileId, target->fileId);
			}
			else{
				graph.addUnresolved(doc->fileId, names[j]);
			}
		}
	}
}

//showing embedded text

//indents four spaces per level and stops after eight levels
void expandEmbed(explorer& files, Node* doc, int level, HashMap<int, bool>& expanding){
	if (doc == nullptr || doc->doc == nullptr || level > 8){
		return;
	}
	string indent = "";
	for (int s = 0; s < level * 4; s++){
		indent += " ";
	}
	if (expanding.find(doc->fileId) != nullptr){
		cout << indent << "[embed cycle skipped]" << endl;//skips a document already on this path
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
	expanding.remove(doc->fileId);//lets another embed show this document again
}

//prints numbered lines and expands embeds below them
void showWithEmbeds(explorer& files, Node* doc){
	if (doc == nullptr || doc->doc == nullptr){
		return;
	}
	HashMap<int, bool> expanding;
	expanding.insert(doc->fileId, true);//marks the main document as being shown

	for (int i = 1; i <= doc->doc->getLineCount(); i++){
		LineNode* line = doc->doc->getLine(i);
		cout << i << " [" << line->author << "] " << line->text << endl;
		string name;
		if (isEmbedLine(line->text, name)){
			expandEmbed(files, resolveEmbed(files, doc, name), 1, expanding);
		}
	}
}

//counts the distinct documents this one embeds
int embedsOut(EmbedGraph& graph, int fileId)
{
	GraphVertex* vertex = graph.getVertex(fileId);
	if (vertex == nullptr)
	{
		return 0;
	}
	return vertex->outgoing.getCount();
}
