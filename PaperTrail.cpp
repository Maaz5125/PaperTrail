/*
=====================================================================
  FUNCTION KEY: what you can call from main(), grouped by header
  (reference only, nothing here runs)
=====================================================================

---- DataStructures.h (5.1) -----------------------------------------
DynamicArray<T>   push(v) pop() removeAT(i) getCount() empty() [i]
CircularQueue<T>  push(v) pop(out) get(i) getCount() empty()
Stack<T>          push(v) pop() peek(out) isEmpty() clear()
HashMap<K,V>      insert(k,v) find(k) -> V* or NULL   remove(k) getCount()
BoundedMinHeap<T> (k)  push(item,score) pop(item,score)      -> 5.10 similar
stableMergeSort(arr, first, last, desc)                  -> stable sort of ints
BPlusTree<>       add_posting(tok,{fileId,lineId}) remove_posting(...)
                  find_postings(tok) scan_prefix(prefix, entries)
BloomFilter       add_word(w) might_contain(w) merge_filter(other)

---- Document.h (5.3, 5.4): one Document per file Node --------------
findLine(lineId)                -> LineNode* (LineID map, O(1))
getLine(n)                      -> LineNode* at line n (AVL select)
getLineCount()
print()                         -> "1 [alice] text" for every line (show)
authors()                       -> "alice 2 lines" ... (authors cmd)
stageInsert(n, text, author)    -> insert n / add (add = lineCount+1)
stageEdit(n, text, author)      -> edit n
stageDelete(n)                  -> delete n
getOperations()                 -> staged queue (count = staged N)
clearOperations()               -> empty the queue AFTER a save
discard()                       -> undo staged ops, prints result
insertLine/deleteLine/editLine  -> raw ops by LineID (used by merge/view)
global: lineCounter             -> last LineID handed out

---- Commit(5,5).h (5.5): ONE CommitGraph for the whole program -----
createRoot(no_commands)                -> root commit for a new document
save(head, doc->getOperations(), no_commands) -> new commit (you move node->head)
mergeCommit(tgtHead, incHead, applied, no_commands) -> used inside merge()
addHead(commit)                 -> fork: second document points here
release(commit)                 -> drop a head ref (emptybin / exit)
printLog(head)                  -> log
view(head, commitId, docName)   -> view cN
findCommon(a, b, CommonResult&) -> common (ancestor, firstAhead, secondAhead)
find(id)
copyDocumentLines(src, dst)     -> fork: deep copy lines, same LineIDs

---- fivePointTwo.h (5.2): explorer = folder tree --------------------
Node fields: doc, head, name, isFolder, fileId, lastModified, star, parent
mkdir(name)  newFile(name, no_commands, graph)  cd(path)  pwd()  open(path)
breadcrumb()                    -> prompt text, print it + " $ "
ls(key, order)                  -> key: name|modified|size|ext, order: asc|desc
star(p) unstar(p) props: getSize(node), getLineCount(node), getExtension(n)
rm(path)  bin()  reStore(n)  emptybin()
resolvePath(path)               -> Node* or NULL (use for fork/merge/common)
getPath(node)                   -> "/a/b.txt"

---- fivepointsixMERGE.h (5.6) ---------------------------------------
merge(exp, incomingName, targetName, graph, embeds, inputStream, no_commands)
  (inputStream = cin, or the script stream so keep/take come from the file)

---- 5.7.h (5.7 search) ----------------------------------------------
WordBuffer.processSentence(text) -> tokenises a line
update_index(op, fileId, tree)  -> call for every op on save/merge
update_filter(filter, op)       -> call for every op on save/merge
search(term, tree, fileIds, fileNames, docs, headFilters)
copy_file_postings(tree, src, new) -> fork
remove_file_postings(tree, id)  -> emptybin
=====================================================================
*/

#include <iostream>
#include <fstream>
#include <string>
#include "DataStructures.h"
#include "Document.h"
#include "fivePointTwo.h"
#include "fivepointsixMERGE.h"
#include "5.7.h"
#include "fivePointEIGHT.h"
#include "fivePointNine.h"

//never include FivePointFive.h, it defines Commit a 2nd time



using namespace std;

#include <cmath>
#include "SihMihLarihTih.h"
#include "fivepointELEven.h"
//everything shared by all commands
explorer files;
CommitGraph graph;
BPlusTree<> searchIndex;
docGraph links;
EmbedGraph embeds;
blockList blocks;
int no_commands = 0;//counts the commands that run

//helpers

//reads the next space separated word from pos, moves pos past it
string nextWord(const string& line, int& pos)
{
	int length = (int)line.size();
	while (pos < length && (line[pos] == ' ' || line[pos] == '\t'))
	{
		++pos;
	}
	string word;
	while (pos < length && line[pos] != ' ' && line[pos] != '\t')
	{
		word += line[pos];
		++pos;
	}
	return word;
}

//everything left after pos, without spaces on the ends
string restOf(const string& line, int pos)
{
	int start = pos;
	int end = (int)line.size() - 1;
	while (start <= end && (line[start] == ' ' || line[start] == '\t'))
	{
		++start;
	}
	//skip spaces tabs and carriage returns at the end
	while (end >= start && (line[end] == ' ' || line[end] == '\t' || line[end] == '\r'))
	{
		--end;
	}
	if (start > end)
	{
		return "";
	}
	return line.substr(start, end - start + 1);
}

//"..." -> text, \" becomes a quote. prints the error itself
bool parseQuoted(const string& raw, string& text)
{
	int length = (int)raw.size();
	if (length < 2 || raw[0] != '"' || raw[length - 1] != '"')
	{
		cout << "error: text must be inside double quotes" << endl;
		return false;
	}
	text = "";
	for (int i = 1; i < length - 1; ++i)
	{
		if (raw[i] == '\\' && i + 1 < length - 1 && raw[i + 1] == '"')
		{
			text += '"';
			++i;
		}
		else if (raw[i] == '"')
		{
			cout << "error: text must be inside double quotes" << endl;//a quote in the middle that isnt escaped
			return false;
		}
		else text += raw[i];
	}
	if ((int)text.size() > 200)
	{
		cout << "error: line text is longer than 200 characters" << endl;
		return false;
	}
	return true;
}

//string -> positive int, false if its not a number
bool toInt(const string& word, int& value)
{
	if (word == "" || word.size() > 9)
	{
		return false;
	}
	value = 0;
	for (int i = 0; i < (int)word.size(); ++i)
	{
		if (word[i] < '0' || word[i] > '9')
		{
			return false;
		}
		value = value * 10 + (word[i] - '0');
	}
	return true;
}

bool isValidAuthor(const string& author)
{
	if (author.size() < 1 || author.size() > 16)
	{
		return false;
	}
	for (int i = 0; i < (int)author.size(); ++i)
	{
		char c = author[i];
		if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')))
		{
			return false;
		}
	}
	return true;
}

//"1 op" / "2 ops"
string plural(int n, const string& word)
{
	if (n == 1)
	{
		return to_string(n) + " " + word;
	}
	return to_string(n) + " " + word + "s";
}

//open doc or NULL + error
Node* needOpenDoc()
{
	Node* d = files.getOpenedDoc();
	if (d == NULL)
	{
		cout << "error: no document is open" << endl;
	}
	return d;
}

//resolves a path that must be a document, prints the error otherwise
Node* needDoc(const string& path)
{
	Node* d = files.resolvePath(path);
	if (d == NULL)
	{
		cout << "error: " << path << " does not exist" << endl;
		return NULL;
	}
	if (d->isFolder == true)
	{
		cout << "error: " << path << " is a folder, not a document" << endl;
		return NULL;
	}
	return d;
}

bool hasStaged(Node* d)
{
	if (d->doc->getOperations().getCount() > 0)
	{
		cout << "error: " << d->name << " has staged changes; save or discard first" << endl;
		return true;
	}
	return false;
}

//index + commit filter follow saved text, so feed them every op of the new commit
void indexCommit(Node* d, Commit* com)
{
	for (int i = 0; i < com->ops.getCount(); ++i)
	{
		const LineOperation& op = com->ops.get(i);
		update_index(op, d->fileId, searchIndex);
		update_filter(com->filter, op);
	}
}

//=================== commands ===================

//as <author> add|insert|edit|delete ...
void cmdAs(const string& line, int pos)
{
	string author = nextWord(line, pos);
	string verb = nextWord(line, pos);
	if (author == "" || verb == "")
	{
		cout << "error: usage: as <author> add|insert|edit|delete ..." << endl;
		return;
	}
	if (isValidAuthor(author) == false)
	{
		cout << "error: invalid author \"" << author << "\"" << endl;
		return;
	}
	Node* d = needOpenDoc();
	if (d == NULL)
	{
		return;
	}
	Document* doc = d->doc;
	int lines = doc->getLineCount();
	int n = 0;
	string text;
	bool ok = false;

	if (verb == "add")
	{
		string raw = restOf(line, pos);
		if (raw == "")
		{
			cout << "error: usage: as <author> add \"text\"" << endl;
			return;
		}
		if (parseQuoted(raw, text) == false)
		{
			return;
		}
		if (lines >= 5000)
		{
			cout << "error: limit of 5000 lines per document reached" << endl;
			return;
		}
		ok = doc->stageInsert(lines + 1, text, author);
	}
	else if (verb == "insert" || verb == "edit")
	{
		string number = nextWord(line, pos);
		string raw = restOf(line, pos);
		if (number == "" || raw == "" || toInt(number, n) == false)
		{
			cout << "error: usage: as <author> " << verb << " <n> \"text\"" << endl;
			return;
		}
		if (parseQuoted(raw, text) == false)
		{
			return;
		}
		if (verb == "insert")
		{
			if (n < 1 || n > lines + 1)
			{
				cout << "error: cannot insert at line " << n << " (the document has " << lines
					<< " lines; use 1 to " << lines + 1 << ")" << endl;
				return;
			}
			if (lines >= 5000)
			{
				cout << "error: limit of 5000 lines per document reached" << endl;
				return;
			}
			ok = doc->stageInsert(n, text, author);
		}
		else
		{
			if (n < 1 || n > lines)
			{
				cout << "error: line " << n << " does not exist (the document has " << lines << " lines)" << endl;
				return;
			}
			ok = doc->stageEdit(n, text, author);
		}
	}
	else if (verb == "delete")
	{
		string number = nextWord(line, pos);
		if (number == "" || restOf(line, pos) != "" || toInt(number, n) == false)
		{
			cout << "error: usage: as <author> delete <n>" << endl;
			return;
		}
		if (n < 1 || n > lines)
		{
			cout << "error: line " << n << " does not exist (the document has " << lines << " lines)" << endl;
			return;
		}
		ok = doc->stageDelete(n);
	}
	else if (verb == "embed")
	{
		string name = nextWord(line, pos);
		if (name.empty() || !restOf(line, pos).empty())
		{
			cout << "error: usage: as <author> embed <name>" << endl;
			return;
		}

		if (lines >= 5000)
		{
			cout << "error: limit of 5000 lines per document reached" << endl;
			return;
		}

		ok = embedCommand(files, embeds, d, author, name);
		if (!ok)
		{
			return;
		}
	}
	else
	{
		cout << "error: unknown command \"" << verb << "\"" << endl;
		return;
	}

	if (ok == false)
	{
		cout << "error: " << verb << " failed" << endl;
		return;
	}
	//the op we just made is the last one in the staging queue
	const CircularQueue<LineOperation>& ops = doc->getOperations();
	const LineOperation& op = ops.get(ops.getCount() - 1);
	string name = "DeleteLine";
	if (op.type == "insert")
	{
		name = "InsertLine";
	}
	else if (op.type == "edit")
	{
		name = "EditLine";
	}
	cout << "staged " << name << "(L" << op.lineId << ")" << endl;
	if (op.type != "delete")
	{
		LineNode* node = doc->findLine(op.lineId);
		if (node != NULL)
		{
			blocks.checkLine(lineNumberOf(node), node->text);
		}
	}
}

void cmdShow()
{
	Node* d = needOpenDoc();
	if (d == NULL)
	{
		return;
	}
	showWithEmbeds(files, d);
	linkVertex* vertex = links.getVertex(d->fileId);
	
	int outgoing;
	int incoming;

	if (vertex == NULL)
	{
		outgoing = 0;
		incoming = 0;
	}
	else
	{
		outgoing = vertex->out.getCount();
		incoming = vertex->in.getCount();
	}

	cout << d->name << " | head c" << d->head->id << " | " << d->doc->getLineCount() << " lines | staged "
		<< d->doc->getOperations().getCount() << " | links out " << outgoing
		<< " | backlinks " << incoming << " | blocked "<<blocks.blockedCount(*d->doc) << endl;
}

void cmdSave()
{
	Node* d = needOpenDoc();
	if (d == NULL)
	{
		return;
	}
	const CircularQueue<LineOperation>& staged = d->doc->getOperations();
	int count = staged.getCount();
	if (count == 0)
	{
		cout << "nothing to save" << endl;
		return;
	}
	DynamicArray<EmbedChange> changes;
	if (!checkSaveEmbeds(files, embeds, d, staged, changes))
	{
		return;
	}

	Commit* com = graph.save(d->head, staged, no_commands);
	if (com == NULL)
	{
		rollbackEmbeds(embeds, changes);
		cout << "error: save failed" << endl;
		return;
	}
	d->head = com;
	indexCommit(d, com);
	applySavedOps(links, files, d, com->ops);
	d->doc->clearOperations();
	d->lastModified = no_commands;
	cout << "saved c" << com->id << " (" << plural(count, "op") << ")" << endl;
}

void cmdView(const string& arg)
{
	Node* d = needOpenDoc();
	if (d == NULL)
	{
		return;
	}
	int id = 0;
	if (arg.size() < 2 || arg[0] != 'c' || toInt(arg.substr(1), id) == false)
	{
		cout << "error: usage: view <commit>" << endl;
		return;
	}
	graph.view(d->head, id, d->name);
}

void cmdCommon(const string& first, const string& second)
{
	Node* a = needDoc(first);
	if (a == NULL)
	{
		return;
	}
	Node* b = needDoc(second);
	if (b == NULL)
	{
		return;
	}
	CommonResult res;
	graph.findCommon(a->head, b->head, res);
	if (res.ancestor == NULL)
	{
		cout << "error: " << a->name << " and " << b->name << " share no common ancestor" << endl;
		return;
	}
	cout << "common ancestor: c" << res.ancestor->id << " (depth " << res.ancestor->depth << ")" << endl;
	//one line per doc: "x is N commits ahead (c4, c5)"
	for (int side = 0; side < 2; ++side)
	{
		Node* who = a;
		DynamicArray<int>* ahead = &res.firstAhead;
		if (side == 1)
		{
			who = b;
			ahead = &res.secondAhead;
		}
		cout << who->name << " is " << plural(ahead->getCount(), "commit") << " ahead";
		if (ahead->getCount() > 0)
		{
			cout << " (";
			for (int i = 0; i < ahead->getCount(); ++i)
			{
				if (i > 0)
				{
					cout << ", ";
				}
				cout << "c" << (*ahead)[i];
			}
			cout << ")";
		}
		cout << endl;
	}
}

void cmdFork(const string& srcName, const string& newName)
{
	Node* src = needDoc(srcName);
	if (src == NULL || hasStaged(src))
	{
		return;
	}
	Node* node = files.forkFile(src, newName, no_commands);
	if (node == NULL)
	{
		return;//createNode already printed why
	}
	node->doc = new Document();
	if (copyDocumentLines(*src->doc, *node->doc) == false)
	{
		cout << "error: fork failed" << endl;
		return;
	}
	node->head = src->head;//same head commit, shared DAG
	graph.addHead(src->head);
	copy_file_postings(searchIndex, src->fileId, node->fileId);
	documentAppeared(links, files, node);
	//give the fork its own vertex and copy its saved embeds
	embeds.addVertex(node->fileId);
	embeds.copyEdges(src->fileId, node->fileId);
	resolvePending(files, embeds);
	cout << "created " << node->name << " (F" << node->fileId << ") as a fork of "
		<< src->name << " at c" << src->head->id << endl;
}

void cmdMerge(const string& inName, const string& targetName, istream& input)
{
	Node* target = files.resolvePath(targetName);
	Commit* oldHead = NULL;
	if (target != NULL)
	{
		oldHead = target->head;
	}
	merge(files, inName, targetName, graph, embeds, input, no_commands);
	//update search and links if the merge made a commit
	if (target != NULL && target->head != oldHead)
	{
		indexCommit(target, target->head);
		applySavedOps(links, files, target, target->head->ops);
		for (int i = 0; i < target->head->ops.getCount(); ++i) //ali.. warn for line jo mereg
		{
			const LineOperation& op = target->head->ops.get(i);
			if (op.type == "delete")
			{
				continue;
			}
			LineNode* node = target->doc->findLine(op.lineId);
			if (node != NULL)
			{
				blocks.checkLine(lineNumberOf(node), node->text);
			}
		}
	}
}

void cmdSearch(const string& term)
{
	DynamicArray<Node*> docs;
	files.liveDocs(docs);
	DynamicArray<int> ids;
	DynamicArray<string> names;
	DynamicArray<Document*> texts;
	DynamicArray<const BloomFilter*> filters;
	for (int i = 0; i < docs.getCount(); ++i)
	{
		ids.push(docs[i]->fileId);
		names.push(docs[i]->name);
		texts.push(docs[i]->doc);
		filters.push(&docs[i]->head->filter);
	}
	search(term, searchIndex, ids, names, texts, filters);
}

void cmdRm(const string& path)
{
	Node* item = files.resolvePath(path);
	if (item == NULL || item->parent == NULL)
	{
		files.rm(path);
		return;
	}

	DynamicArray<Node*> docs;
	if (item->isFolder)
	{
		files.collectFiles(item, docs);
	}
	else
	{
		docs.push(item);
	}

	//check every document before moving anything
	for (int i = 0; i < docs.getCount(); ++i)
	{
		if (hasStaged(docs[i]))
		{
			return;
		}
	}

	//remove links while the old paths still exist
	for (int i = 0; i < docs.getCount(); ++i)
	{
		documentRemoved(links, files, docs[i]);

		removeEmbedDocument(files, embeds, graph, docs[i]);//removes from the graph as well
	}
	files.rm(path);
}

void cmdRestore(int number)
{
	Node* item = files.reStore(number);
	if (item == NULL)
	{
		return;
	}
	DynamicArray<Node*> docs;
	if (item->isFolder)
	{
		files.collectFiles(item, docs);
	}
	else
	{
		docs.push(item);
	}
	//add all vertices first so references inside the folder can resolve
	for (int i = 0; i < docs.getCount(); ++i)
	{
		links.addVertex(docs[i]->fileId);
		embeds.addVertex(docs[i]->fileId);
	}
	for (int i = 0; i < docs.getCount(); ++i)
	{
		documentAppeared(links, files, docs[i]);
		rescanDocument(files, embeds, docs[i]);
	}
	resolvePending(files, embeds);
}

void cmdEmptyBin()
{
	//free commits + postings before the nodes are deleted
	DynamicArray<Node*> docs;
	files.binDocs(docs);
	for (int i = 0; i < docs.getCount(); ++i)
	{
		remove_file_postings(searchIndex, docs[i]->fileId);
		graph.release(docs[i]->head);
		docs[i]->head = NULL;
	}
	files.emptybin();
}

void cmdSimilar(int k, int percent)
{
	//collect live documents outside the recycle bin
	DynamicArray<Node*> documents;
	files.liveDocs(documents);
	int document_count = documents.getCount();

	//bubble sort by file id from smallest to largest
	for (int pass = 0; pass < document_count - 1; pass++)
	{
		for (int i = 0; i < document_count - 1 - pass; i++)
		{
			if (documents[i]->fileId > documents[i + 1]->fileId)
			{
				Node* temp = documents[i];
				documents[i] = documents[i + 1];
				documents[i + 1] = temp;
			}
		}
	}

	//each index refers to the same document in all three arrays
	//the explorer allows up to 50 documents
	DynamicArray<string> shingles[50];
	DynamicArray<bool> bloom_filters[50];
	HashMap<string, bool> shingle_sets[50];

	//prepare each document once from its current working text
	for (int i = 0; i < document_count; i++)
	{
		buildShingles(*documents[i]->doc, shingles[i], shingle_sets[i]);

		if (shingles[i].empty())
		{
			continue;
		}

		buildShingleBloom(shingles[i], bloom_filters[i]);
	}

	BoundedMinHeap<string> top_pairs(k);
	double threshold = percent / 100.0;

	//visit each pair once in file id order
	for (int i = 0; i < document_count; i++)
	{
		if (shingles[i].empty())
		{
			continue;
		}

		for (int j = i + 1; j < document_count; j++)
		{
			if (shingles[j].empty())
			{
				continue;
			}

			double bloom_score;
			double exact_score;

			similarityScore(shingles[i], bloom_filters[i], shingle_sets[i],
				shingles[j], bloom_filters[j], shingle_sets[j], bloom_score, exact_score);

			//use the unrounded bloom score for the threshold
			if (bloom_score < threshold)
			{
				continue;
			}

			//round the percentages for display
			int bloom_percent = int(std::floor(bloom_score * 100.0 + 0.5 + 1e-12));
			int exact_percent = int(std::floor(exact_score * 100.0 + 0.5 + 1e-12));

			string row = documents[i]->name + " " + documents[j]->name + " " + to_string(bloom_percent) + "% " + to_string(exact_percent) + "%";

			//check existing commit history for a shared ancestor
			CommonResult common;
			graph.findCommon(documents[i]->head, documents[j]->head, common);

			if (common.ancestor != nullptr)
			{
				row = row +  " fork-related (LCA c" + to_string(common.ancestor->id) + ")";
			}

			//rank pairs by their unrounded bloom score
			top_pairs.push(row, bloom_score);
		}
	}

	if (top_pairs.empty())
	{
		cout << "no pairs at or above " << percent << "%" << endl;
		return;
	}

	//the heap pops the lowest score first so print the rows backward
	DynamicArray<string> rows;
	string row;
	double score;

	while (top_pairs.pop(row, score))
	{
		rows.push(row);
	}

	cout << "rank A B bloom exact note" << endl;

	for (int i = rows.getCount() - 1; i >= 0; i--)
	{
		int rank = rows.getCount() - i;
		cout << rank << " " << rows[i] << endl;
	}
}

void cmdFpTestBloom(int bit_count, int hash_count, int word_count)
{
	DynamicArray<bool> bloom_filter;
	for (int i = 0; i < bit_count; i++)
	{
		bloom_filter.push(false);
	}

	//insert the words starting with w
	for (int i = 0; i < word_count; i++)
	{
		addBloomWord(bloom_filter, "w" + to_string(i), hash_count);
	}

	const int query_count = 10000;
	int false_positives = 0;
	//every hit is a false positive because no x words were inserted
	for (int i = 0; i < query_count; i++)
	{
		if (shingleMightContain(bloom_filter, "x" + to_string(i), hash_count))
		{
			false_positives++;
		}
	}
	
	double load = double(hash_count) * word_count / bit_count;
	double formula_percent = 100.0 * std::pow(1.0 - std::exp(-load), hash_count);
	double measured_percent = 100.0 * false_positives / query_count;

	cout << "fptest bloom m=" << bit_count << " k=" << hash_count << " n=" << word_count << endl;
	cout << "formula : " << formula_percent << "% (1 - e^(-kn/m))^k" << endl;
	cout << "measured : " << measured_percent << "% (" << false_positives << " of " << query_count << " queries answered \"probably present\")" << endl;
}
//ali
void cmdFpTestCounting(int counter_count, int hash_count, int word_count)
{
	counterBloom filter(counter_count, hash_count);
	//insert the words starting with w
	for (int i = 0; i < word_count; i++)
	{
		filter.add("w" + to_string(i));
	}
	const int query_count = 10000;
	int false_positives = 0;
	//every hit is a false positive because no x words were inserted
	for (int i = 0; i < query_count; i++)
	{
		if (filter.mightHave("x" + to_string(i)))
		{
			false_positives++;
		}
	}
	double load = double(hash_count) * word_count / counter_count;
	double formula_percent = 100.0 * std::pow(1.0 - std::exp(-load), hash_count);
	double measured_percent = 100.0 * false_positives / query_count;
	cout << "fptest counting m=" << counter_count << " k=" << hash_count << " n=" << word_count << endl;
	cout << "formula : " << formula_percent << "% (1 - e^(-kn/m))^k" << endl;
	cout << "measured : " << measured_percent << "% (" << false_positives << " of " << query_count << " queries answered \"probably present\")" << endl;
	cout << "saturated : " << filter.saturated() << " of " << counter_count << " counters at 15" << endl;
}
void cmdBroken()
{
	//start at one because file ids start at one
	for (int id = 1; id < links.slotCount(); id++)
	{
		Node* doc = files.findFile(id);
		if (doc == NULL)
		{
			continue;
		}

		string name = displayName(files, doc);

		//print both kinds before moving to the next file id
		const linkVertex* link = links.getVertex(id);
		if (link != NULL)
		{
			for (int i = 0; i < link->unresolved.getCount(); i++)
			{
				cout << name << " -> " << link->unresolved[i].written << " (link)" << endl;
			}
		}

		const GraphVertex* embed = embeds.getVertex(id);
		if (embed != NULL)
		{
			for (int i = 0; i < embed->unresolved.getCount(); i++)
			{
				cout << name << " -> " << embed->unresolved[i].name << " (embed)" << endl;
			}
		}
	}
}

//runs a console command
bool execute(const string& line, istream& in)
{
	int pos = 0;
	string cmd = nextWord(line, pos);
	if (cmd == "as")
	{
		cmdAs(line, pos);
		return true;
	}

	DynamicArray<string> w;
	w.push(cmd);
	string word = nextWord(line, pos);
	while (word != "")
	{
		w.push(word);
		word = nextWord(line, pos);
	}

	int arguments_number = w.getCount() - 1;

	if (cmd == "exit")
	{
		return false;
	}
	else if (cmd == "pwd")
	{
		if (arguments_number != 0) cout << "error: usage: pwd" << endl;
		else files.pwd();
	}
	else if (cmd == "cd")
	{
		if (arguments_number != 1) cout << "error: usage: cd <path>" << endl;
		else files.cd(w[1]);
	}
	else if (cmd == "ls")
	{
		if (arguments_number > 2)
		{
			cout << "error: usage: ls [name|modified|size|ext] [asc|desc]" << endl;
		}
		else
		{
			string key = "name";
			string order = "asc";
			if (arguments_number >= 1) key = w[1];
			if (arguments_number == 2) order = w[2];
			files.ls(key, order);
		}
	}
	else if (cmd == "mkdir")
	{
		if (arguments_number != 1) cout << "error: usage: mkdir <name>" << endl;
		else files.mkdir(w[1]);
	}
	else if (cmd == "new")
	{
		if (arguments_number != 1) cout << "error: usage: new <name>" << endl;
		else
		{
			Node* created = files.newFile(w[1], no_commands, graph);
			if (created != NULL)
			{
				documentAppeared(links, files, created);
				
				embeds.addVertex(created->fileId);//add the new document to the embed graph

				
				resolvePending(files, embeds);//connect saved embeds that were waiting for this document
			}
		}
	}
	else if (cmd == "open")
	{
		if (arguments_number != 1) cout << "error: usage: open <name>" << endl;
		else files.open(w[1]);
	}
	else if (cmd == "star")
	{
		if (arguments_number != 1) cout << "error: usage: star <name>" << endl;
		else files.star(w[1]);
	}
	else if (cmd == "unstar")
	{
		if (arguments_number != 1) cout << "error: usage: unstar <name>" << endl;
		else files.unstar(w[1]);
	}
	else if (cmd == "props")
	{
		if (arguments_number != 1) cout << "error: usage: props <name>" << endl;
		else files.props(w[1]);
	}
	else if (cmd == "rm")
	{
		if (arguments_number != 1) cout << "error: usage: rm <name>" << endl;
		else cmdRm(w[1]);
	}
	else if (cmd == "bin")
	{
		if (arguments_number != 0) cout << "error: usage: bin" << endl;
		else files.bin();
	}
	else if (cmd == "restore")
	{
		int n = 0;
		if (arguments_number != 1 || toInt(w[1], n) == false) cout << "error: usage: restore <n>" << endl;
		else cmdRestore(n);
	}
	else if (cmd == "emptybin")
	{
		if (arguments_number != 0) cout << "error: usage: emptybin" << endl;
		else cmdEmptyBin();
	}
	else if (cmd == "show")
	{
		if (arguments_number != 0) cout << "error: usage: show" << endl;
		else cmdShow();
	}
	else if (cmd == "authors")
	{
		if (arguments_number != 0) cout << "error: usage: authors" << endl;
		else
		{
			Node* d = needOpenDoc();
			if (d != NULL) d->doc->authors();
		}
	}
	else if (cmd == "save")
	{
		if (arguments_number != 0) cout << "error: usage: save" << endl;
		else cmdSave();
	}
	else if (cmd == "discard")
	{
		if (arguments_number != 0) cout << "error: usage: discard" << endl;
		else
		{
			Node* d = needOpenDoc();
			if (d != NULL) d->doc->discard();
		}
	}
	else if (cmd == "log")
	{
		if (arguments_number != 0) cout << "error: usage: log" << endl;
		else
		{
			Node* d = needOpenDoc();
			if (d != NULL) graph.printLog(d->head);
		}
	}
	else if (cmd == "view")
	{
		if (arguments_number != 1) cout << "error: usage: view <commit>" << endl;
		else cmdView(w[1]);
	}
	else if (cmd == "fork")
	{
		if (arguments_number != 2) cout << "error: usage: fork <doc> <new-name>" << endl;
		else cmdFork(w[1], w[2]);
	}
	else if (cmd == "common")
	{
		if (arguments_number != 2) cout << "error: usage: common <doc1> <doc2>" << endl;
		else cmdCommon(w[1], w[2]);
	}
	else if (cmd == "merge")
	{
		if (arguments_number != 3 || w[2] != "into") cout << "error: usage: merge <incoming> into <current>" << endl;
		else cmdMerge(w[1], w[3], in);
	}
	else if (cmd == "search")
	{
		if (arguments_number != 1) cout << "error: usage: search <word> or search <prefix>*" << endl;
		else cmdSearch(w[1]);
	}
	else if (cmd == "similar")
	{
		int k = 0;
		int percent = 80;
		if (arguments_number < 1 || arguments_number > 2 || !toInt(w[1], k) || k < 1 ||
			(arguments_number == 2 && (!toInt(w[2], percent) || percent > 100)))
		{
			cout << "error: usage: similar <k> [percent]" << endl;
		}
		else
		{
			cmdSimilar(k, percent);
		}
	}
	else if (cmd == "fptest")
	{
		int bit_count = 0;
		int hash_count = 0;
		int word_count = 0;
		if (arguments_number != 4 || (w[1] != "bloom" && w[1]!="counting") || !toInt(w[2], bit_count) || bit_count == 0 || !toInt(w[3], hash_count) || hash_count == 0 || !toInt(w[4], word_count))
		{
			cout << "error: usage: fptest <bloom|counting> <m> <k> <n>" << endl;
		}
		else if (w[1] == "bloom")
		{
			cmdFpTestBloom(bit_count, hash_count, word_count);
		}
		else
		{
			cmdFpTestCounting(bit_count, hash_count, word_count);
		}
	}
	else if (cmd == "backlinks")
	{
		if (arguments_number != 0) cout << "error: usage: backlinks" << endl;
		else backlinks(links, files);
	}
	else if (cmd == "related")
	{
		int hops = 0;
		if (arguments_number != 1 || !toInt(w[1], hops)) cout << "error: usage: related <h>" << endl;
		else related(links, files, hops);
	}
	else if (cmd == "broken")
	{
		if (arguments_number != 0) cout << "error: usage: broken" << endl;
		else cmdBroken();
	}
	else if (cmd == "orphans")
	{
		if (arguments_number != 0) cout << "error: usage: orphans" << endl;
		else orphans(links, files);
	}
	else if (cmd == "block")
	{
		if (arguments_number != 1) cout << "error: usage: block <word>" << endl;
		else blocks.block(w[1]);
		}
	else if (cmd == "unblock")
	{
		if (arguments_number != 1) cout << "error: usage: unblock <word>" << endl;
		else blocks.unblock(w[1]);
		}
	else if (cmd == "blocked")
	{
		if (arguments_number != 0) cout << "error: usage: blocked" << endl;
		else blocks.printBlocked();
		}
	else if (cmd == "check" || cmd == "fuzz")
	{
		cout << "error: " << cmd << " is not implemented yet" << endl;
	}
	else
	{
		cout << "error: unknown command \"" << cmd << "\"" << endl;
	}
	return true;
}

bool runStream(istream& in, bool echo);

//opens a script and runs its commands
bool run_file(const string& fileName)
{
	ifstream file(fileName);
	if (!file)
	{
		cout << "error: " << fileName << " does not exist" << endl;
		return true;
	}
	return runStream(file, true);
}

//handles run or sends the command to execute
bool runCommandLine(const string& line, istream& in)
{
	int pos = 0;
	if (nextWord(line, pos) != "run")
	{
		return execute(line, in);
	}

	string fileName = nextWord(line, pos);
	if (fileName.empty() || !restOf(line, pos).empty())
	{
		cout << "error: usage: run <file>" << endl;
		return true;
	}

	return run_file(fileName);
}

//reads commands from the terminal or a file
//returns false if exit was typed
bool runStream(istream& in, bool echo)
{
	string line;
	while (true)
	{
		if (!echo)
		{
			cout << files.breadcrumb() << " $ ";
		}
		if (!getline(in, line))
		{
			if (!echo)
			{
				cout << endl;
			}
			return true;
		}

		line = restOf(line, 0);
		if (line.empty() || line[0] == '#')
		{
			continue;
		}

		if (echo)
		{
			cout << files.breadcrumb() << " $ " << line << endl;
		}

		no_commands++;
		if (!runCommandLine(line, in))
		{
			return false;
		}
	}
}

//on exit: drop every head so all commits cascade free
void releaseAll()
{
	DynamicArray<Node*> docs;
	files.liveDocs(docs);
	files.binDocs(docs);
	for (int i = 0; i < docs.getCount(); ++i)
	{
		graph.release(docs[i]->head);
		docs[i]->head = NULL;
	}
}

int main()
{
	cout << "1. Read commands from the terminal\n";
	cout << "2. Read commands from a file\n";
	cout << "Choose 1 or 2: ";

	int choice;
	cin >> choice;

	if (choice != 1 && choice != 2)
	{
		cout << "error: choose 1 or 2" << endl;
		return 0;
	}
	//ckear leftover

	string leftover;
	getline(cin, leftover);

	if (choice == 1)
	{
		runStream(cin, false);
	}
	else
	{
		cout << "Enter the script filename: ";

		string fileName;
		if (getline(cin, fileName))
		{
			run_file(fileName);
		}
	}

	releaseAll();
	return 0;
}
