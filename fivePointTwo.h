// file explorer type shi
#pragma once
#include <iostream>
#include "DataStructures.h"
#include "Document.h"
#include "Commit(5,5).h"
using namespace std;
struct Node
{
	Document* doc = NULL;
	Commit* head = NULL;
	string name;
	//Node* left;
	//Node* right;
	DynamicArray<Node*> children; //cuz N-ary tree rather than bi 
	Node* parent = NULL;
	string properties;
	string folderPath;
	bool isFolder;
	//file shi
	int lastModified = 0;
	//	int createdTick;
	int fileId = 0;
	bool star = false;
	//recycling shi under here
	int binNumber = 0;
	Node(string n, bool fol)
	{
		this->name = n;
		this->isFolder = fol;
	}
	~Node()
	{
		for (int i = 0;i < children.getCount();++i)
		{
			delete children[i];
		}
		delete doc;//folders have NULL here, deleting NULL is fine
	}
};
class explorer
{
	Node* root;
	Node* recycleBin;
	HashMap<string, Node*> pathTable;
	Node* currFolder;
	Node* openedDoc;
	int nextFileId = 1;
	int nextBinNo = 1;
	int docCount = 0;
public:
	explorer()
	{
		root = new Node("", true);
		recycleBin = new Node("", true);
		currFolder = root;
		openedDoc = NULL;
		pathTable.insert("/", root);
	}
	explorer(const explorer& temp) = delete;
	explorer& operator=(const explorer& temp) = delete; //both dnt allow copying of object of explorer 
	~explorer()
	{
		delete root;
		delete recycleBin;
	}
	bool isValidName(const string& name) 
	{
		if (name.size() < 1 || name.size() > 32) //1-32 characters and allowed ones
		{
			return false;
		}
		int verifier = 0;
		for (int i = 0;i < name.size();++i)
		{
			if ((name[i] >= 65 && name[i] <= 90) || (name[i] >= 97 && name[i] <= 122 || (name[i] >= 48 && name[i] <= 57) || name[i] == '.' || name[i] == '-' || name[i] == '_'))
			{
				++verifier;
			}
		}
		if (verifier == name.size())
		{
			return true;
		}
		else return false;
	}

	/*string getPath()
	{
		Node* temp = root;
		string printable = root->folderPath;
		while (temp != NULL)
		{
			temp = temp->parent;
			printable[printable.size() + 1] = '/';
			int s, i = printable.size();
			s += root->folderPath.size();
			for (i;i < s;++i)
			{
				int count = 0;
				printable[i] = root->folderPath[count];
				++count;
			}
		}
		return printable;
	}*/


	string getPath(Node* node)
	{
		if (node == root)
		{
			return "/";
		}

		Node* temp = node;
		string printable = "";
		while (temp != root)
		{
			printable = "/" + temp->name + printable; //prints type shi like uni/fast/dihsa/project.txt
			temp = temp->parent;
		}
		return printable;
	}
	Node* resolvePath(const string& path)
	{
		string full;
		if (path.size() > 0 && path[0] == '/')
		{
			full = "/";
		}
		else
		{
			full = getPath(currFolder); //start from folder we in cuh
		}

		const int length = (int)(path.size());
		string step = "";
		for (int i = 0; i <= length; ++i)
		{
			if (i < length && path[i] != '/')//collect letters until we hit a '/' or the end of the path
			{
				step += path[i];
				continue;
			}


			if (step == "")
			{
				//empty step eg the first '/' of an absolute path
			}
			else if (step == "..")
			{
				if (full == "/")
				{
					return nullptr;   //nothing above the root
				}
				//find the last '/' and cut everything after it
				int lastSlash = 0;
				for (int j = 0; j < static_cast<int>(full.size()); ++j)
				{
					if (full[j] == '/')
					{
						lastSlash = j;
					}
				}
				if (lastSlash == 0)
				{
					full = "/";       //e.g. "/university" -> "/"
				}
				else
				{
					full = full.substr(0, lastSlash);
				}
			}
			else
			{
				if (full == "/")
				{
					full = full + step;
				}
				else
				{
					full = full + "/" + step;
				}
			}
			step = "";
		}

		Node** found = pathTable.find(full);
		if (found == nullptr)
		{
			return nullptr;
		}
		return *found;
	}

	Node* createNode(const string& name, bool isFolder)
	{
		if (isValidName(name) == false)
		{
			cout << "error: invalid name \"" << name << "\"" << endl;
			return nullptr;
		}
		string folderPath = getPath(currFolder);
		string newPath;
		if (folderPath == "/")
		{
			newPath = "/" + name;
		}
		else
		{
			newPath = folderPath + "/" + name;
		}
		if (pathTable.find(newPath) != NULL)
		{
			cout << "error: " << name << " already exists in " << folderPath << endl;
			return NULL;
		}
		if (isFolder == false && docCount >= 50)
		{
			cout << "error: limit of 50 documents reached" << endl;
			return NULL;
		}
		Node* node = new Node(name, isFolder);
		node->parent = currFolder;
		currFolder->children.push(node);//tree
		pathTable.insert(newPath, node);//path
		return node;
	}
	void mkdir(const string& name)
	{
		createNode(name, true);
	}
	//getters for main
	Node* getOpenedDoc()
	{
		return openedDoc;
	}
	//every file under node (folders skipped)
	void collectFiles(Node* node, DynamicArray<Node*>& out)
	{
		for (int i = 0; i < node->children.getCount(); ++i)
		{
			Node* temp = node->children[i];
			if (temp->isFolder == true)
			{
				collectFiles(temp, out);
			}
			else out.push(temp);
		}
	}
	void liveDocs(DynamicArray<Node*>& out)
	{
		collectFiles(root, out);
	}
	Node* findFile(int id)
	{
		DynamicArray<Node*> all;
		liveDocs(all);
		for (int i = 0; i < all.getCount(); ++i)
		{
			if (all[i]->fileId == id)
			{
				return all[i];
			}
		}
		return NULL;
	}
	//for the 5.12 fuzzer (restore numbers live on the bin's top items)
	Node* getRecycleBin()
	{
		return recycleBin;
	}
	Node* getCurrFolder()
	{
		return currFolder;
	}
	void binDocs(DynamicArray<Node*>& out)
	{
		collectFiles(recycleBin, out);
	}
	//fork: new file in the same folder as src, main fills doc and head
	Node* forkFile(Node* src, const string& newName, int tick)
	{
		Node* saved = currFolder;
		currFolder = src->parent;//createNode makes it in currFolder
		Node* node = createNode(newName, false);
		currFolder = saved;
		if (node == NULL)
		{
			return NULL;
		}
		node->fileId = nextFileId;
		++nextFileId;
		node->lastModified = tick;
		++docCount;
		return node;
	}
	Node* newFile(const string& name, int tick, CommitGraph& graph)
	{
		Node* node = createNode(name, false);
		if (node == NULL)
		{
			return NULL;
		}
		node->fileId = nextFileId;
		++nextFileId;
		node->lastModified = tick;
		node->doc = new Document();//empty text for the file
		node->head = graph.createRoot(tick);//every new doc starts with a root commit
		++docCount;
		cout << "created " << name << " (F" << node->fileId << ")" << endl;
		return node;
	}
	void cd(const string& path)
	{
		if (path == ".." && currFolder == root)
		{
			cout << "error: already at the root" << endl;
			return;
		}
		Node* trgt = resolvePath(path);
		if (trgt == NULL)
		{
			cout << "error: " << path << " does not exist" << endl;
			return;
		}
		if (trgt->isFolder == false)
		{
			cout << "error: " << path << " is not a folder" << endl;
			return;
		}
		currFolder = trgt;
		openedDoc = NULL;//cd closese it
	}
	void pwd()
	{
		cout << getPath(currFolder) << endl;
	}
	void open(const string& path)
	{
		Node* target = resolvePath(path);
		if (target == nullptr)
		{
			cout << "error: " << path << " does not exist" << endl;
			return;
		}
		if (target->isFolder)
		{
			cout << "error: " << path << " is a folder, not a document" << endl;
			return;
		}
		openedDoc = target;
		currFolder = target->parent; //prompt shows the doc's own folder
	}






	//the thing before the dollar sign cuh
	string breadcrumb()
	{
		DynamicArray<string> segments; 	//collect names from the bottom up... like segments[0] is the v last one
		if (openedDoc != nullptr)
		{
			segments.push(openedDoc->name);
		}
		Node* temp = currFolder;
		while (temp != root)
		{
			segments.push(temp->name);
			temp = temp->parent;
		}
		string full = "root"; //full version : root, then the segments top - down
		for (int i = segments.getCount() - 1; i >= 0; --i)
		{
			full = full + " > " + segments[i];
		}
		if ((int)full.size() <= 40)
		{
			return full;
		}
		string prefix = "root > ... > ";//keep adding segments from the right while it fits
		string tail = segments[0];
		for (int i = 1; i < segments.getCount(); ++i)
		{
			string candidate = segments[i] + " > " + tail;
			if ((int)(prefix.size() + candidate.size()) > 40)
			{
				break;
			}
			tail = candidate;
		}
		return prefix + tail;
	}



	string getExtension(const string& name)
	{
		int lastDot = -1;
		for (int i = 0; i < name.size(); ++i)
		{
			if (name[i] == '.')
			{
				lastDot = i;
			}
		}
		if (lastDot == -1)
		{
			return "";
		}
		return name.substr(lastDot);//from lastDot to the end
	}
	int getLineCount(Node* file)
	{
		if (file->doc == NULL)
		{
			return 0;
		}
		return file->doc->getLineCount();
	}
	int getSize(Node* file)
	{
		//sum of line lengths + 1 newline per line
		if (file->doc == NULL)
		{
			return 0;
		}
		int size = 0;
		int lines = file->doc->getLineCount();
		for (int i = 1; i <= lines; ++i)
		{
			size += (int)file->doc->getLine(i)->text.size() + 1;
		}
		return size;
	}

	void props(const string& path) //properties type shi of file.txt or .allat
	{
		Node* target = resolvePath(path);
		if (target == nullptr)
		{
			cout << "error: " << path << " does not exist" << endl;
			return;
		}
		if (target->isFolder == true)
		{
			cout << "error: only files have properties" << endl;
			return;
		}

		cout << "name: " << target->name << endl;
		cout << "extension: " << getExtension(target->name) << endl;
		cout << "lines: " << getLineCount(target) << endl;
		cout << "size: " << getSize(target) << " bytes" << endl;
		cout << "last modified: t=" << target->lastModified << endl;
		if (target->star == true)
		{
			cout << "starred: yes" << endl;
		}
		else
		{
			cout << "starred: no" << endl;
		}
	}

	void star(const string& path)
	{
		Node* temp = resolvePath(path);
		if (temp == nullptr)
		{
			cout << "error: " << path << " does not exist" << endl;
			return;
		}
		if (temp->isFolder == true) //ainnoway we putting a star w a folder.. files only... no diddying
		{
			cout << "error: only files can be starred" << endl;
			return;
		}
		if (temp->star == true)
		{
			cout << "error: " << temp->name << " is already starred" << endl;
		}
		else temp->star = true;
	}

	void unstar(const string& path)
	{
		Node* temp = resolvePath(path);
		if (temp == nullptr)
		{
			cout << "error: " << path << " does not exist" << endl;
			return;
		}
		if (temp->isFolder == true)
		{
			cout << "error: only files can be starred" << endl;
			return;
		}
		if (temp->star == false)
		{
			cout << "error: " << temp->name << " is not starred" << endl;
		}
		else temp->star = false;
	}



	char toLower(char c)
	{
		if (c >= 65 && c <= 90)
		{
			return c + 32;
		}
		else return c;
	}
	int compareText(const string& a, const string& b)
	{
		int i = 0;
		while (i < (int)a.size() && i < (int)b.size())
		{
			char x = toLower(a[i]);
			char y = toLower(b[i]);
			if (x != y)
			{
				return x - y;
			}
			++i;
		}
		return (int)a.size() - (int)b.size();
	}
	int compareNodes(Node* a, Node* b, const string& key)
	{
		if (key == "size")
		{
			return getSize(a) - getSize(b);
		}
		if (key == "modified")
		{
			return a->lastModified - b->lastModified;
		}
		if (key == "ext")
		{
			return compareText(getExtension(a->name), getExtension(b->name));
		}
		return compareText(a->name, b->name);   //"name"
	}

	void sortNodes(DynamicArray<Node*>& items, int first, int last, const string& key, bool descending)
	{
		if (first >= last)
		{
			return;
		}
		int mid = first + (last - first) / 2;
		sortNodes(items, first, mid, key, descending);
		sortNodes(items, mid + 1, last, key, descending);
		int length = last - first + 1;
		Node** merged = new Node * [length];
		int left = first;
		int right = mid + 1;
		int next = 0;
		while (left <= mid && right <= last)
		{
			int result = compareNodes(items[left], items[right], key);
			bool takeLft;
			if (descending == true)
			{
				takeLft = result >= 0;
			}
			else
			{
				takeLft = result <= 0;
			}
			if (takeLft == true)
			{
				merged[next++] = items[left++];
			}
			else
			{
				merged[next++] = items[right++];
			}
		}
		while (left <= mid)
		{
			merged[next++] = items[left++];
		}
		while (right <= last)
		{
			merged[next++] = items[right++];
		}
		for (int i = 0;i < length;++i)
		{
			items[first + i] = merged[i];
		}
		delete[] merged;//kaboom
	}

	// ls work begins here, night of 28th after left from 27

	string padRight(const string& txt, int width)
	{
		string printable = txt;
		while (printable.size() < width)
		{
			printable += " ";
		}
		return printable;

	}
	string padLeft(const string& txt, int width)
	{
		string printable = txt;
		while (printable.size() < width)
		{
			printable = " " + printable;
		}
		return printable;
	}

	void printFileRow(Node* dooc)
	{
		string printable;
		if (dooc->star == true)
		{
			printable = "* ";
		}
		else
		{
			printable = " ";
		}
		printable += padRight(dooc->name, 17);
		printable += to_string(getLineCount(dooc)) + " lines"; //it will work when sadat ka kaam done
		printable += padLeft(to_string(getSize(dooc)), 6) + " B t=" + to_string(dooc->lastModified);
		cout << printable << endl;
	}



	//oui
	void ls(const string& key, const string& orderr)
	{
		if (key != "name" && key != "modified" && key != "size" && key != "ext")
		{
			cout << "error: usage: ls [name|modified|size|ext] [asc|desc]" << endl;
			return;
		}
		if (orderr != "asc" && orderr != "desc")
		{
			cout << "error: usage: ls [name|modified|size|ext] [asc|desc]" << endl;
			return;
		}
		bool descending = false;
		if (orderr == "desc")
		{
			descending = true;
		}
		DynamicArray<Node*> starredFile;
		DynamicArray<Node*> folders;
		DynamicArray<Node*> otherFiles;
		for (int i = 0; i < currFolder->children.getCount();++i)
		{
			Node* temp = currFolder->children[i];
			if (temp->isFolder == true)
			{
				folders.push(temp);
			}
			else if (temp->star == true)
			{
				starredFile.push(temp);
			}
			else otherFiles.push(temp); //if it aint even that then i'm thora sa restarded
		}
		//sort allat 3 cuh
		sortNodes(starredFile, 0, starredFile.getCount() - 1, key, descending);
		sortNodes(folders, 0, folders.getCount() - 1, "name", false);//always A to Z
		sortNodes(otherFiles, 0, otherFiles.getCount() - 1, key, descending);

		//ez
		for (int i = 0; i < starredFile.getCount(); ++i)
		{
			printFileRow(starredFile[i]);
		}
		for (int i = 0; i < folders.getCount(); ++i)
		{
			cout << "  " << folders[i]->name << "/" << endl;
		}
		for (int i = 0; i < otherFiles.getCount(); ++i)
		{
			printFileRow(otherFiles[i]);
		}
	}

	void removePaths(Node* temp, const string& path)
	{
		pathTable.remove(path);
		for (int i = 0;i < temp->children.getCount();++i)
		{
			Node* temp2 = temp->children[i];
			removePaths(temp2, path + "/" + temp2->name);//rem paths js like that
		}
	}
	void addPaths(Node* temp, const string& path)
	{
		pathTable.insert(path, temp);
		for (int i = 0;i < temp->children.getCount();++i)
		{
			Node* temp2 = temp->children[i];
			addPaths(temp2, path + "/" + temp2->name); //same shi but this time add
		}
	}
	string joinPath(const string& folderPath, const string& name)
	{
		if (folderPath == "/")
		{
			return "/" + name;
		}
		else
		{
			return folderPath + "/" + name;
		}
	}
	bool isIn(Node* temp, Node* target)
	{
		Node* temp2 = temp;
		while (temp2 != NULL)
		{
			if (temp2 == target)
			{
				return true;
			}
			temp2 = temp2->parent;
		}
		return false;
	}
	void rm(const string& path)
	{
		Node* parent = NULL;
		Node* temp = resolvePath(path);
		if (temp == NULL)
		{
			cout << "error: " << path << " does not exist" << endl;
			return;
		}
		if (temp == root)
		{
			cout << "error: cannot remove the root" << endl;
			return;
		}
		Node* oldparent = temp->parent;
		temp->folderPath = getPath(oldparent);
		removePaths(temp, getPath(temp));

		for (int i = 0;i < oldparent->children.getCount();++i)
		{
			if (oldparent->children[i] == temp)
			{
				oldparent->children.removeAT(i);
				break;
			}
		}
		//send bin asap
		temp->parent = recycleBin;
		recycleBin->children.push(temp);
		temp->binNumber = nextBinNo;
		++nextBinNo;

		//case of if we in the file wehn del

		if (openedDoc != nullptr && isIn(openedDoc, temp) == true)
		{
			openedDoc = nullptr;
		}
		if (isIn(currFolder, temp) == true)
		{
			currFolder = oldparent;
		}

		if (temp->isFolder == true)
		{
			cout << "moved " << temp->name << "/ to the recycle bin as item " << temp->binNumber << endl;
		}
		else
		{
			cout << "moved " << temp->name << " to the recycle bin as item " << temp->binNumber << endl;
		}
	}
	int countDocs(Node* node)
	{
		if (node->isFolder == false)
		{
			return 1;
		}
		int counter = 0;
		for (int i = 0;i < node->children.getCount();++i)
		{
			counter += countDocs(node->children[i]);

		}
		return counter;
	}



	//printing shiyt
	void bin()
	{
		if (recycleBin->children.getCount() == 0)
		{
			cout << "the bin is empty" << endl;
			return;
		}
		for (int i = 0; i < recycleBin->children.getCount(); ++i)
		{
			Node* temp = recycleBin->children[i];
			string printable = to_string(temp->binNumber) + "  ";
			if (temp->isFolder)
			{
				int docs = countDocs(temp);
				printable += padRight(temp->name + "/", 15) + "from " + temp->folderPath;
				printable += "   (" + to_string(docs) + " documents)";
			}
			else
			{
				printable += padRight(temp->name, 15) + "from " + temp->folderPath;
			}
			cout << printable << endl;
		}
	}

	string addRestored(const string& name)
	{
		string ext = getExtension(name);
		string base = name.substr(0, name.size() - ext.size());
		return base + "_restored" + ext;
	}

	Node* reStore(int n)
	{
		Node* temp = NULL;
		int index = -1;
		for (int i = 0;i < recycleBin->children.getCount();++i)
		{
			if (recycleBin->children[i]->binNumber == n)
			{
				temp = recycleBin->children[i];
				index = i;
				break;
			}
		}
		if (temp == NULL)
		{
			cout << "error: the bin has no item " << n << endl;
			return NULL;
		}
		Node* target = root;
		bool available = false;
		Node** found = pathTable.find(temp->folderPath);
		if (found != nullptr && (*found)->isFolder)
		{
			target = *found;
			available = true;
		}
		string oldName = temp->name;
		bool taken = false; //:)
		string folderPathh = getPath(target);
		while (pathTable.find(joinPath(folderPathh, temp->name)) != nullptr)
		{
			temp->name = addRestored(temp->name);
			taken = true;
		}
		//move it from the bin back into the tree
		recycleBin->children.removeAT(index);//removeAt(index);
		temp->parent = target;
		target->children.push(temp);
		string newPath = joinPath(folderPathh, temp->name);
		addPaths(temp, newPath);
		temp->binNumber = 0;

		cout << "restored " << newPath;
		if (available == false && taken == true)
		{
			cout << " (its folder is not available; " << oldName << " was taken)";
		}
		else if (available == false)
		{
			cout << " (its folder " << temp->folderPath << " is not available)";
		}
		else if (taken == true)
		{
			cout << " (" << oldName << " was taken)";
		}
		cout << endl;
		temp->folderPath = "";
		return temp;
	}

	void emptybin()
	{
		int items = recycleBin->children.getCount();
		int docs = 0;
		//count first, then delete... after delete there's nothing left to count
		for (int i = 0; i < items; ++i)
		{
			docs += countDocs(recycleBin->children[i]);
			delete recycleBin->children[i];
		}
		while (recycleBin->children.empty() == false)
		{
			recycleBin->children.pop();
		}
		docCount -= docs;   //freed docs stop counting toward the 50
		cout << "emptied the bin: " << items;
		if (items == 1)
		{
			cout << " item";
		}
		else cout << " items";
		cout << " deleted permanently, " << docs;
		if (docs == 1)
		{
			cout << " document";
		}
		else cout << " documents";
		cout << " freed" << endl;
	}
	//hmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm
		//izko commit kr???????????????????????
};
