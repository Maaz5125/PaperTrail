#pragma once
//5.12 stuff
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <new>
#include <cstdlib>
#include "DataStructures.h"
#include "Document.h"
#include "fivePointTwo.h"
#include "Commit(5,5).h"
#include "5.7.h"
#include "fivePointEIGHT.h"
#include "fivePointNine.h"
#include "fivepointELEven.h"
using namespace std;

extern explorer files;
extern CommitGraph graph;
extern BPlusTree<> searchIndex;
extern docGraph links;
extern EmbedGraph embeds;
extern blockList blocks;
extern int no_commands;
bool execute(const string& line, istream& in);
void releaseAll();

//---- alloc tracker ----

unsigned long long allocsMade = 0;
unsigned long long allocsFreed = 0;

//malloc, not new
void* operator new(size_t size){
    if (size == 0){
        size = 1;
    }
    void* p = malloc(size);
    if (p == nullptr){
        throw bad_alloc();
    }
    allocsMade++;
    return p;
}

void* operator new[](size_t size){
    return ::operator new(size);
}

void* operator new(size_t size, const nothrow_t&) noexcept{
    if (size == 0){
        size = 1;
    }
    void* p = malloc(size);
    if (p != nullptr){
        allocsMade++;
    }
    return p;
}

void* operator new[](size_t size, const nothrow_t& tag) noexcept{
    return ::operator new(size, tag);
}

void operator delete(void* p) noexcept{
    if (p == nullptr){
        return;
    }
    allocsFreed++;
    free(p);
}

void operator delete[](void* p) noexcept{
    ::operator delete(p);
}

//rest just forward
void operator delete(void* p, size_t) noexcept{
    ::operator delete(p);
}

void operator delete[](void* p, size_t) noexcept{
    ::operator delete(p);
}

void operator delete(void* p, const nothrow_t&) noexcept{
    ::operator delete(p);
}

void operator delete[](void* p, const nothrow_t&) noexcept{
    ::operator delete(p);
}

unsigned long long liveAllocs(){
    return allocsMade - allocsFreed;
}

bool printAllocReport(){
    unsigned long long live = liveAllocs();
    cout << "allocations: " << allocsMade << " made, " << allocsFreed << " freed, " << live << " live" << endl;
    if (live > 0){
        cout << "LEAK: " << live << " live allocations" << endl;
        return false;
    }
    return true;
}

//---- wiping ----

//kills globals, call emptyEngineBack after
void freeEverything(){
    releaseAll();
    files.~explorer();
    graph.~CommitGraph();
    searchIndex.~BPlusTree();
    links.~docGraph();
    embeds.~EmbedGraph();
    blocks.~blockList();
}

void emptyEngineBack(){
    new (&files) explorer();
    new (&graph) CommitGraph();
    new (&searchIndex) BPlusTree<>();
    new (&links) docGraph();
    new (&embeds) EmbedGraph();
    new (&blocks) blockList();
}

void resetEngine(){
    freeEverything();
    emptyEngineBack();
    lineCounter = 0;
    no_commands = 0;
}

//---- checker ----

bool checkOn = false;
int checkedCount = 0;
bool checkFailed = false;

bool invariantFail(const string& name, const string& detail){
    cout << "INVARIANT FAILED: " << name << ": " << detail << endl;
    checkFailed = true;
    return false;
}

void collectAllDocs(DynamicArray<Node*>& out){
    files.liveDocs(out);
    files.binDocs(out);
}

//saved text cache
struct SavedTexts{
    DynamicArray<Node*> docs;
    DynamicArray<Document*> texts;

    ~SavedTexts(){
        for (int i = 0; i < texts.getCount(); i++){
            delete texts[i];
        }
    }

    Document* of(Node* d){
        for (int i = 0; i < docs.getCount(); i++){
            if (docs[i] == d){
                return texts[i];
            }
        }
        Document* saved = new Document();
        if (d->head != nullptr){
            graph.rebuildDocument(d->head, d->head->id, *saved);
        }
        docs.push(d);
        texts.push(saved);
        return saved;
    }
};

//avl

//-1 means bad
int checkAVLNode(LineNode* node, LineNode* parent, const string& docName){
    if (node == nullptr){
        return 0;
    }

    string where = docName + ", node L" + to_string(node->lineId);
    if (node->parent != parent){
        invariantFail("avl-parent", where + ", wrong parent pointer");
        return -1;
    }

    int leftH = checkAVLNode(node->left, node, docName);
    if (leftH == -1){
        return -1;
    }
    int rightH = checkAVLNode(node->right, node, docName);
    if (rightH == -1){
        return -1;
    }

    int bf = leftH - rightH;
    if (bf < -1 || bf > 1){
        invariantFail("avl-balance", where + ", balance factor " + to_string(bf));
        return -1;
    }

    int realH = 1 + (leftH > rightH ? leftH : rightH);
    if (node->height != realH){
        invariantFail("avl-height", where + ", height " + to_string(node->height) + " should be " + to_string(realH));
        return -1;
    }

    int leftSize = node->left ? node->left->subTreeSize : 0;
    int rightSize = node->right ? node->right->subTreeSize : 0;
    int realSize = 1 + leftSize + rightSize;
    if (node->subTreeSize != realSize){
        invariantFail("avl-size", where + ", size " + to_string(node->subTreeSize) + " should be " + to_string(realSize));
        return -1;
    }

    return realH;
}

//tree vs map
bool checkLineMapNode(LineNode* node, Document* doc, const string& docName, int& count){
    if (node == nullptr){
        return true;
    }
    if (!checkLineMapNode(node->left, doc, docName, count)){
        return false;
    }
    if (doc->findLine((int)node->lineId) != node){
        return invariantFail("avl-map", docName + ", L" + to_string(node->lineId) + " is in the tree but not in the map");
    }
    count++;
    return checkLineMapNode(node->right, doc, docName, count);
}

bool checkLineMap(Document* doc, const string& docName){
    int treeNodes = 0;
    if (!checkLineMapNode(doc->getRoot(), doc, docName, treeNodes)){
        return false;
    }
    if (treeNodes != doc->getMapCount()){
        return invariantFail("avl-map", docName + ", tree has " + to_string(treeNodes) + " lines but the map has " + to_string(doc->getMapCount()));
    }
    return true;
}

bool checkAVL(){
    DynamicArray<Node*> docs;
    collectAllDocs(docs);
    for (int i = 0; i < docs.getCount(); i++){
        Node* n = docs[i];
        if (n->doc == nullptr){
            return invariantFail("avl-map", n->name + " has no text");
        }
        if (checkAVLNode(n->doc->getRoot(), nullptr, n->name) == -1){
            return false;
        }
        if (!checkLineMap(n->doc, n->name)){
            return false;
        }
    }
    return true;
}

//dag

//1 on path, 2 done
bool dagHasCycle(Commit* c, HashMap<int, int>& colour){
    if (c == nullptr){
        return false;
    }
    int* state = colour.find(c->id);
    if (state != nullptr){
        return *state == 1;
    }
    colour.insert(c->id, 1);
    if (dagHasCycle(c->parent1, colour) || dagHasCycle(c->parent2, colour)){
        return true;
    }
    colour.insert(c->id, 2);
    return false;
}

void collectReachableCommits(Commit* c, HashMap<int, bool>& seen, DynamicArray<Commit*>& all){
    if (c == nullptr || seen.find(c->id) != nullptr){
        return;
    }
    seen.insert(c->id, true);
    all.push(c);
    collectReachableCommits(c->parent1, seen, all);
    collectReachableCommits(c->parent2, seen, all);
}

bool checkDAG(){
    DynamicArray<Node*> docs;
    collectAllDocs(docs);

    HashMap<int, int> colour;
    HashMap<int, bool> seen;
    DynamicArray<Commit*> allCommits;

    for (int i = 0; i < docs.getCount(); i++){
        Node* n = docs[i];
        if (n->head == nullptr || graph.find(n->head->id) != n->head){
            return invariantFail("dag-head", n->name + " has a head that is not in the graph");
        }
        if (dagHasCycle(n->head, colour)){
            return invariantFail("dag-cycle", "cycle reachable from " + n->name);
        }
        collectReachableCommits(n->head, seen, allCommits);
    }

    //heads + kids
    HashMap<int, int> expectedRefs;
    for (int i = 0; i < allCommits.getCount(); i++){
        expectedRefs.insert(allCommits[i]->id, 0);
    }
    for (int i = 0; i < docs.getCount(); i++){
        int* r = expectedRefs.find(docs[i]->head->id);
        (*r)++;
    }

    for (int i = 0; i < allCommits.getCount(); i++){
        Commit* c = allCommits[i];
        int expectedDepth = 0;
        if (c->parent1 != nullptr){
            expectedDepth = c->parent1->depth + 1;
            (*expectedRefs.find(c->parent1->id))++;
        }
        if (c->parent2 != nullptr){
            if (c->parent2->depth + 1 > expectedDepth){
                expectedDepth = c->parent2->depth + 1;
            }
            (*expectedRefs.find(c->parent2->id))++;
        }
        if (c->depth != expectedDepth){
            return invariantFail("dag-depth", "c" + to_string(c->id) + " has depth " + to_string(c->depth) + ", should be " + to_string(expectedDepth));
        }
    }

    for (int i = 0; i < allCommits.getCount(); i++){
        Commit* c = allCommits[i];
        int expected = *expectedRefs.find(c->id);
        if (c->refCount != expected){
            return invariantFail("dag-refcount", "c" + to_string(c->id) + " has refcount " + to_string(c->refCount) + ", should be " + to_string(expected));
        }
    }
    return true;
}

//b+ tree

string firstTokenOf(const BPlusNode<3>* node){
    if (node->isLeaf){
        return node->entries[0]->token;
    }
    return node->firstToken;
}

//leaf 1-2, inner 2-3
bool checkBPlusNode(const BPlusNode<3>* node, bool isRoot, int depth, int& leafDepth, DynamicArray<const BPlusNode<3>*>& leaves){
    if (node->isLeaf){
        if (leafDepth == -1){
            leafDepth = depth;
        }
        else if (depth != leafDepth){
            return invariantFail("bplus-fill", "leaves at different depths (" + to_string(leafDepth) + " and " + to_string(depth) + ")");
        }
        if (node->count > 2 || (!isRoot && node->count < 1)){
            return invariantFail("bplus-fill", "leaf has " + to_string(node->count) + " keys");
        }
        for (int i = 0; i < node->count; i++){
            if (node->entries[i] == nullptr || node->entries[i]->postings.empty()){
                return invariantFail("bplus-fill", "empty entry in a leaf");
            }
            if (i > 0 && node->entries[i - 1]->token >= node->entries[i]->token){
                return invariantFail("bplus-order", "\"" + node->entries[i - 1]->token + "\" comes before \"" + node->entries[i]->token + "\" in a leaf");
            }
        }
        leaves.push(node);
        return true;
    }

    if (node->count > 3 || node->count < 2){
        return invariantFail("bplus-fill", "internal node has " + to_string(node->count) + " children");
    }
    for (int i = 0; i < node->count; i++){
        if (node->children[i] == nullptr){
            return invariantFail("bplus-fill", "missing child pointer");
        }
        if (!checkBPlusNode(node->children[i], false, depth + 1, leafDepth, leaves)){
            return false;
        }
    }
    if (firstTokenOf(node->children[0]) != node->firstToken){
        return invariantFail("bplus-order", "node's first token is out of date");
    }
    for (int i = 1; i < node->count; i++){
        if (node->separators[i - 1] != firstTokenOf(node->children[i])){
            return invariantFail("bplus-order", "separator \"" + node->separators[i - 1] + "\" does not match its child");
        }
    }
    return true;
}

bool checkLeafLinks(const DynamicArray<const BPlusNode<3>*>& leaves){
    if (leaves.empty()){
        return true;
    }
    const BPlusNode<3>* curr = leaves[0];
    for (int i = 0; i < leaves.getCount(); i++){
        if (curr != leaves[i]){
            return invariantFail("bplus-leaf", "leaf chain skips or repeats a leaf");
        }
        if (curr->next != nullptr && curr->entries[curr->count - 1]->token >= curr->next->entries[0]->token){
            return invariantFail("bplus-leaf", "keys go down across a leaf link at \"" + curr->next->entries[0]->token + "\"");
        }
        curr = curr->next;
    }
    if (curr != nullptr){
        return invariantFail("bplus-leaf", "last leaf still points somewhere");
    }
    return true;
}

Node* docById(DynamicArray<Node*>& docs, int fileId){
    for (int i = 0; i < docs.getCount(); i++){
        if (docs[i]->fileId == fileId){
            return docs[i];
        }
    }
    return nullptr;
}

//bin docs too
bool checkPostings(SavedTexts& saved){
    DynamicArray<Node*> docs;
    collectAllDocs(docs);

    DynamicArray<const BPlusEntry*> entries;
    searchIndex.scan_prefix("", entries);

    WordBuffer words;
    for (int i = 0; i < entries.getCount(); i++){
        const BPlusEntry* entry = entries[i];
        for (int j = 0; j < entry->postings.getCount(); j++){
            const SearchPosting& p = entry->postings[j];
            string where = "\"" + entry->token + "\" F" + to_string(p.fileId) + " L" + to_string(p.lineId);

            Node* d = docById(docs, p.fileId);
            if (d == nullptr){
                return invariantFail("bplus-posting", where + ", no such document");
            }
            LineNode* line = saved.of(d)->findLine((int)p.lineId);
            if (line == nullptr){
                return invariantFail("bplus-posting", where + ", line is not in the saved text of " + d->name);
            }
            words.processSentence(line->text);
            if (!has_word(words, entry->token)){
                return invariantFail("bplus-posting", where + ", the line does not have that word");
            }
            if (!d->head->filter.might_contain(entry->token)){
                return invariantFail("bplus-posting", where + ", head c" + to_string(d->head->id) + " of " + d->name + " does not have the word");
            }
        }
    }
    return true;
}

bool checkBPlus(SavedTexts& saved){
    const BPlusNode<3>* root = searchIndex.getRoot();
    if (root != nullptr){
        int leafDepth = -1;
        DynamicArray<const BPlusNode<3>*> leaves;
        if (!checkBPlusNode(root, true, 0, leafDepth, leaves)){
            return false;
        }
        if (!checkLeafLinks(leaves)){
            return false;
        }
    }
    return checkPostings(saved);
}

//bloom

//no false negatives
bool checkBloom(SavedTexts& saved){
    DynamicArray<Node*> docs;
    collectAllDocs(docs);

    WordBuffer words;
    for (int i = 0; i < docs.getCount(); i++){
        Node* d = docs[i];
        Document* text = saved.of(d);
        for (int l = 1; l <= text->getLineCount(); l++){
            words.processSentence(text->getLine(l)->text);
            for (int w = 0; w < words.getWordCount(); w++){
                if (!d->head->filter.might_contain(words.getWord(w))){
                    return invariantFail("bloom-false-negative", d->name + ", head c" + to_string(d->head->id) + " says no to \"" + words.getWord(w) + "\"");
                }
            }
        }
    }
    return true;
}

//links / embeds

//rebuild from scratch
void rebuildLinks(SavedTexts& saved, docGraph& fresh){
    DynamicArray<Node*> live;
    files.liveDocs(live);
    for (int i = 0; i < live.getCount(); i++){
        fresh.addVertex(live[i]->fileId);
    }
    for (int i = 0; i < live.getCount(); i++){
        Document* text = saved.of(live[i]);
        for (int l = 1; l <= text->getLineCount(); l++){
            changeAllLinks(fresh, files, live[i], text->getLine(l)->text, +1);
        }
    }
}

//order doesnt matter
bool sameEdges(docGraph& g, DynamicArray<linkEdge>& a, DynamicArray<linkEdge>& b){
    if (a.getCount() != b.getCount()){
        return false;
    }
    for (int i = 0; i < a.getCount(); i++){
        int idx = g.findEdge(b, a[i].fileID);
        if (idx == -1 || b[idx].count != a[i].count){
            return false;
        }
    }
    return true;
}

//"" if same
string compareLinks(docGraph& real, docGraph& fresh){
    int slots = real.slotCount() > fresh.slotCount() ? real.slotCount() : fresh.slotCount();
    for (int f = 1; f < slots; f++){
        linkVertex* a = real.getVertex(f);
        linkVertex* b = fresh.getVertex(f);
        if (a == nullptr && b == nullptr){
            continue;
        }
        string who = "F" + to_string(f);
        if (a == nullptr || b == nullptr){
            return who + " is in one graph but not the other";
        }
        if (!sameEdges(fresh, a->out, b->out)){
            return who + " outgoing links differ";
        }
        if (!sameEdges(fresh, a->in, b->in)){
            return who + " backlinks differ";
        }
        if (a->unresolved.getCount() != b->unresolved.getCount()){
            return who + " unresolved list differs";
        }
        for (int i = 0; i < a->unresolved.getCount(); i++){
            int idx = fresh.findUnresolved(b, a->unresolved[i].fullPath);
            if (idx == -1 || b->unresolved[idx].counter != a->unresolved[i].counter){
                return who + " unresolved " + a->unresolved[i].fullPath + " differs";
            }
        }
    }
    return "";
}

//cycle ones stay unresolved
void rebuildEmbeds(SavedTexts& saved, EmbedGraph& fresh){
    DynamicArray<Node*> live;
    files.liveDocs(live);
    for (int i = 0; i < live.getCount(); i++){
        fresh.addVertex(live[i]->fileId);
    }
    for (int i = 0; i < live.getCount(); i++){
        Document* text = saved.of(live[i]);
        for (int l = 1; l <= text->getLineCount(); l++){
            DynamicArray<string> names;
            extractEmbeds(text->getLine(l)->text, names);
            for (int k = 0; k < names.getCount(); k++){
                Node* target = resolveEmbed(files, live[i], names[k]);
                DynamicArray<int> cyclePath;
                if (target != nullptr && !wouldCreateCycle(fresh, live[i]->fileId, target->fileId, cyclePath)){
                    fresh.addEdge(live[i]->fileId, target->fileId);
                }
                else{
                    fresh.addUnresolved(live[i]->fileId, names[k]);
                }
            }
        }
    }
}

bool sameEmbedEdges(DynamicArray<GraphEdge>& a, DynamicArray<GraphEdge>& b){
    if (a.getCount() != b.getCount()){
        return false;
    }
    for (int i = 0; i < a.getCount(); i++){
        bool matched = false;
        for (int j = 0; j < b.getCount(); j++){
            if (b[j].otherFileId == a[i].otherFileId && b[j].count == a[i].count){
                matched = true;
                break;
            }
        }
        if (!matched){
            return false;
        }
    }
    return true;
}

string compareEmbeds(EmbedGraph& real, EmbedGraph& fresh){
    DynamicArray<Node*> live;
    files.liveDocs(live);

    //live docs only
    int realVertices = 0;
    const DynamicArray<int>& ids = real.getVertexIds();
    for (int i = 0; i < ids.getCount(); i++){
        if (real.getVertex(ids[i]) != nullptr){
            realVertices++;
        }
    }
    if (realVertices != live.getCount()){
        return "graph has " + to_string(realVertices) + " vertices for " + to_string(live.getCount()) + " live documents";
    }

    for (int i = 0; i < live.getCount(); i++){
        int f = live[i]->fileId;
        GraphVertex* a = real.getVertex(f);
        GraphVertex* b = fresh.getVertex(f);
        if (a == nullptr || b == nullptr){
            return live[i]->name + " has no vertex";
        }
        if (!sameEmbedEdges(a->outgoing, b->outgoing)){
            return live[i]->name + " outgoing embeds differ";
        }
        if (!sameEmbedEdges(a->incoming, b->incoming)){
            return live[i]->name + " incoming embeds differ";
        }
        if (a->unresolved.getCount() != b->unresolved.getCount()){
            return live[i]->name + " unresolved embeds differ";
        }
        for (int j = 0; j < a->unresolved.getCount(); j++){
            bool matched = false;
            for (int k = 0; k < b->unresolved.getCount(); k++){
                if (b->unresolved[k].name == a->unresolved[j].name && b->unresolved[k].count == a->unresolved[j].count){
                    matched = true;
                    break;
                }
            }
            if (!matched){
                return live[i]->name + " unresolved embed " + a->unresolved[j].name + " differs";
            }
        }
    }
    return "";
}

//same colour trick
bool embedHasCycle(int fileId, HashMap<int, int>& colour){
    int* state = colour.find(fileId);
    if (state != nullptr){
        return *state == 1;
    }
    colour.insert(fileId, 1);
    GraphVertex* v = embeds.getVertex(fileId);
    if (v != nullptr){
        for (int i = 0; i < v->outgoing.getCount(); i++){
            if (embedHasCycle(v->outgoing[i].otherFileId, colour)){
                return true;
            }
        }
    }
    colour.insert(fileId, 2);
    return false;
}

bool checkGraphs(SavedTexts& saved){
    docGraph freshLinks;
    rebuildLinks(saved, freshLinks);
    string diff = compareLinks(links, freshLinks);
    if (diff != ""){
        return invariantFail("link-graph", diff);
    }

    EmbedGraph freshEmbeds;
    rebuildEmbeds(saved, freshEmbeds);
    diff = compareEmbeds(embeds, freshEmbeds);
    if (diff != ""){
        return invariantFail("embed-graph", diff);
    }

    HashMap<int, int> colour;
    const DynamicArray<int>& ids = embeds.getVertexIds();
    for (int i = 0; i < ids.getCount(); i++){
        if (embedHasCycle(ids[i], colour)){
            return invariantFail("embed-cycle", "cycle through F" + to_string(ids[i]));
        }
    }
    return true;
}

//blocklist

bool checkBlocklist(){
    const DynamicArray<string>& words = blocks.getWords();
    for (int i = 0; i < words.getCount(); i++){
        if (!blocks.inExactSet(words[i])){
            return invariantFail("block-set", words[i] + " is blocked but not in the exact set");
        }
        if (!blocks.countersAboveZero(words[i])){
            return invariantFail("block-counter", words[i] + " has a counter at 0");
        }
    }
    if (blocks.maxCounter() > 15){
        return invariantFail("block-counter", "a counter is at " + to_string(blocks.maxCounter()));
    }
    return true;
}

//all of it

bool runInvariants(){
    SavedTexts saved;
    if (!checkAVL()) return false;
    if (!checkDAG()) return false;
    if (!checkBPlus(saved)) return false;
    if (!checkBloom(saved)) return false;
    if (!checkGraphs(saved)) return false;
    if (!checkBlocklist()) return false;
    return true;
}

void cmdCheckOn(){
    checkOn = true;
    checkedCount = 0;
    checkFailed = false;
}

void cmdCheckOff(){
    cout << "invariants: all ok (checked after " << checkedCount << " commands)" << endl;
    checkOn = false;
}

//skip check/fuzz/run
bool afterCommand(const string& line){
    if (!checkOn){
        return true;
    }
    string first = "";
    int i = 0;
    while (i < (int)line.size() && (line[i] == ' ' || line[i] == '\t')){
        i++;
    }
    while (i < (int)line.size() && line[i] != ' ' && line[i] != '\t'){
        first += line[i];
        i++;
    }
    if (first == "check" || first == "fuzz" || first == "run"){
        return true;
    }
    checkedCount++;
    if (!runInvariants()){
        checkOn = false;
        return false;
    }
    return true;
}

//fuzzer

unsigned long long fuzzState = 0;
int fuzzNameCounter = 1;

void fuzzSeed(unsigned long long seed){
    fuzzState = seed % 2147483648ULL;
}

//lcg from 3.3
unsigned long long fuzzNext(){
    fuzzState = (fuzzState * 1103515245ULL + 12345ULL) % 2147483648ULL;
    return fuzzState;
}

//low bits suck, use top
int fuzzRange(int low, int high){
    if (high <= low){
        return low;
    }
    unsigned long long topBits = fuzzNext() >> 16;
    return low + (int)(topBits % (unsigned long long)(high - low + 1));
}

string randomAuthor(){
    string authors[] = {"alice", "bob", "carol", "dave"};
    return authors[fuzzRange(0, 3)];
}

string randomMergeAnswer(){
    if (fuzzRange(0, 1) == 0){
        return "keep";
    }
    return "take";
}

//words + maybe a link
string randomText(DynamicArray<Node*>& localDocs){
    string words[] = {"eggs", "flour", "honey", "milk", "sugar", "butter", "maple", "syrup", "toast", "spam", "cream", "spice"};
    int len = fuzzRange(1, 5);
    string out = "";
    for (int i = 0; i < len; i++){
        if (i > 0){
            out += " ";
        }
        out += words[fuzzRange(0, 11)];
    }
    int roll = fuzzRange(0, 9);
    if (roll == 0 && !localDocs.empty()){
        out += " [[" + localDocs[fuzzRange(0, localDocs.getCount() - 1)]->name + "]]";
    }
    else if (roll == 1){
        out += " [[d" + to_string(fuzzRange(1, 60)) + ".txt]]";
    }
    return out;
}

string newDocName(){
    return "d" + to_string(fuzzNameCounter++) + ".txt";
}

string newFolderName(){
    return "dir" + to_string(fuzzNameCounter++);
}

//top lines more, for conflicts
int pickLine(int lines){
    if (fuzzRange(0, 1) == 0){
        return fuzzRange(1, lines < 3 ? lines : 3);
    }
    return fuzzRange(1, lines);
}

Node* pickOne(DynamicArray<Node*>& list){
    return list[fuzzRange(0, list.getCount() - 1)];
}

bool hasStagedOps(Node* d){
    return d->doc->getOperations().getCount() > 0;
}

void addChoice(DynamicArray<string>& bag, const string& kind, int weight){
    for (int i = 0; i < weight; i++){
        bag.push(kind);
    }
}

//10 random tries, diverged wins
bool pickMergePair(DynamicArray<Node*>& localDocs, Node*& inc, Node*& target){
    DynamicArray<Node*> clean;
    for (int i = 0; i < localDocs.getCount(); i++){
        if (!hasStagedOps(localDocs[i])){
            clean.push(localDocs[i]);
        }
    }
    if (clean.getCount() < 2){
        return false;
    }
    bool found = false;
    for (int tries = 0; tries < 10; tries++){
        Node* a = pickOne(clean);
        Node* b = pickOne(clean);
        if (a == b){
            continue;
        }
        CommonResult res;
        graph.findCommon(a->head, b->head, res);
        if (res.ancestor == nullptr || res.firstAhead.getCount() == 0){
            continue;
        }
        inc = a;
        target = b;
        found = true;
        if (res.secondAhead.getCount() > 0){
            return true;
        }
    }
    return found;
}

string makeRandomCommand(){
    Node* openDoc = files.getOpenedDoc();
    Node* curr = files.getCurrFolder();
    Node* root = files.resolvePath("/");
    Node* bin = files.getRecycleBin();

    DynamicArray<Node*> localDocs;
    DynamicArray<Node*> localFolders;
    DynamicArray<Node*> cleanDocs;
    for (int i = 0; i < curr->children.getCount(); i++){
        Node* child = curr->children[i];
        if (child->isFolder){
            localFolders.push(child);
            continue;
        }
        localDocs.push(child);
        if (!hasStagedOps(child) && child != openDoc){
            cleanDocs.push(child);
        }
    }
    DynamicArray<Node*> allDocs;
    collectAllDocs(allDocs);
    bool roomForDoc = allDocs.getCount() < 50;
    int lines = 0;
    if (openDoc != nullptr){
        lines = openDoc->doc->getLineCount();
    }
    Node* mergeInc = nullptr;
    Node* mergeTarget = nullptr;
    bool canMerge = pickMergePair(localDocs, mergeInc, mergeTarget);

    DynamicArray<string> bag;
    if (openDoc != nullptr && lines < 5000){
        addChoice(bag, "add", 14);
        addChoice(bag, "insert", 6);
        addChoice(bag, "embed", 2);
    }
    if (openDoc != nullptr && lines > 0){
        addChoice(bag, "edit", 7);
        addChoice(bag, "delete", 4);
    }
    if (openDoc != nullptr && hasStagedOps(openDoc)){
        addChoice(bag, "save", 10);
        addChoice(bag, "discard", 1);
    }
    if (roomForDoc){
        addChoice(bag, "new", 5);
        if (!cleanDocs.empty() || (openDoc != nullptr && !hasStagedOps(openDoc))){
            addChoice(bag, "fork", 4);
        }
    }
    else if (!cleanDocs.empty()){
        addChoice(bag, "rm", 6);
    }
    if (canMerge){
        addChoice(bag, "merge", 8);
    }
    if (!localDocs.empty()){
        addChoice(bag, "open", 5);
        addChoice(bag, "star", 2);
    }
    if (!cleanDocs.empty()){
        addChoice(bag, "rm", 2);
    }
    addChoice(bag, "mkdir", 1);
    if (!localFolders.empty()){
        addChoice(bag, "cd in", 1);
    }
    if (curr != root){
        addChoice(bag, "cd up", 2);
    }
    if (!bin->children.empty()){
        addChoice(bag, "restore", 2);
        addChoice(bag, "emptybin", roomForDoc ? 1 : 4);
    }
    addChoice(bag, "bin", 1);
    addChoice(bag, "block", 2);
    addChoice(bag, "search", 2);

    string kind = bag[fuzzRange(0, bag.getCount() - 1)];
    string who = "as " + randomAuthor() + " ";

    if (kind == "add"){
        return who + "add \"" + randomText(localDocs) + "\"";
    }
    if (kind == "insert"){
        return who + "insert " + to_string(fuzzRange(1, lines + 1)) + " \"" + randomText(localDocs) + "\"";
    }
    if (kind == "edit"){
        return who + "edit " + to_string(pickLine(lines)) + " \"" + randomText(localDocs) + "\"";
    }
    if (kind == "delete"){
        return who + "delete " + to_string(pickLine(lines));
    }
    if (kind == "embed"){
        if (!localDocs.empty() && fuzzRange(0, 2) != 0){
            return who + "embed " + pickOne(localDocs)->name;
        }
        return who + "embed d" + to_string(fuzzRange(1, 60)) + ".txt";
    }
    if (kind == "save"){
        return "save";
    }
    if (kind == "discard"){
        return "discard";
    }
    if (kind == "new"){
        return "new " + newDocName();
    }
    if (kind == "fork"){
        if (openDoc != nullptr && !hasStagedOps(openDoc) && (cleanDocs.empty() || fuzzRange(0, 1) == 0)){
            return "fork " + openDoc->name + " " + newDocName();
        }
        return "fork " + pickOne(cleanDocs)->name + " " + newDocName();
    }
    if (kind == "merge"){
        return "merge " + mergeInc->name + " into " + mergeTarget->name;
    }
    if (kind == "open"){
        return "open " + pickOne(localDocs)->name;
    }
    if (kind == "star"){
        Node* target = pickOne(localDocs);
        if (target->star){
            return "unstar " + target->name;
        }
        return "star " + target->name;
    }
    if (kind == "rm"){
        return "rm " + pickOne(cleanDocs)->name;
    }
    if (kind == "mkdir"){
        return "mkdir " + newFolderName();
    }
    if (kind == "cd in"){
        return "cd " + pickOne(localFolders)->name;
    }
    if (kind == "cd up"){
        return "cd ..";
    }
    if (kind == "restore"){
        return "restore " + to_string(pickOne(bin->children)->binNumber);
    }
    if (kind == "emptybin"){
        return "emptybin";
    }
    if (kind == "bin"){
        return "bin";
    }
    if (kind == "block"){
        string blockWords[] = {"spam", "honey", "junk", "toast"};
        string w = blockWords[fuzzRange(0, 3)];
        if (blocks.inExactSet(w)){
            return "unblock " + w;
        }
        return "block " + w;
    }
    string queries[] = {"eggs", "honey", "ma*", "s*"};
    return "search " + queries[fuzzRange(0, 3)];
}

//eats output
class quietBuffer : public streambuf{
protected:
    int overflow(int c) override{
        return c;
    }
};

void cmdFuzz(unsigned long long seed, int count){
    resetEngine();
    fuzzSeed(seed);
    fuzzNameCounter = 1;
    cmdCheckOn();

    string fileName = "fuzz_" + to_string(seed) + ".txt";
    ofstream out(fileName);
    if (!out){
        cout << "error: cannot write " << fileName << endl;
        checkOn = false;
        return;
    }

    quietBuffer quiet;
    streambuf* screen = cout.rdbuf();

    for (int i = 0; i < count; i++){
        string cmd = makeRandomCommand();

        //write first
        out << cmd << "\n";
        out.flush();

        //5 chars per answer
        string answers = "";
        bool isMerge = cmd.compare(0, 6, "merge ") == 0;
        if (isMerge){
            for (int a = 0; a < 32; a++){
                answers += randomMergeAnswer() + "\n";
            }
        }
        istringstream in(answers);

        cout.rdbuf(&quiet);
        no_commands++;
        execute(cmd, in);
        cout.rdbuf(screen);

        if (isMerge){
            long long used = (long long)in.tellg();
            if (used < 0){
                used = (long long)answers.size();
            }
            out << answers.substr(0, (size_t)(used / 5) * 5);
            out.flush();
        }

        checkedCount++;
        if (!runInvariants()){
            checkOn = false;
            return;
        }
    }

    out.close();
    cout << "fuzz " << seed << ": " << count << " commands run, written to " << fileName << endl;
    cmdCheckOff();
}

//---- hooks ----

bool readCount(const string& word, long long& value){
    if (word == "" || word.size() > 12){
        return false;
    }
    value = 0;
    for (int i = 0; i < (int)word.size(); i++){
        if (word[i] < '0' || word[i] > '9'){
            return false;
        }
        value = value * 10 + (word[i] - '0');
    }
    return true;
}

//check / fuzz
void testingCommand(DynamicArray<string>& w){
    int args = w.getCount() - 1;
    if (w[0] == "check"){
        if (args != 1 || (w[1] != "on" && w[1] != "off")){
            cout << "error: usage: check on|off" << endl;
        }
        else if (w[1] == "on"){
            cmdCheckOn();
        }
        else{
            cmdCheckOff();
        }
        return;
    }

    long long seed = 0;
    long long count = 0;
    if (args != 2 || !readCount(w[1], seed) || !readCount(w[2], count) || count > 1000000){
        cout << "error: usage: fuzz <seed> <count>" << endl;
        return;
    }
    cmdFuzz((unsigned long long)seed, (int)count);
}
