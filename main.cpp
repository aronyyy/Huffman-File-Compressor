#include <iostream>
#include <fstream>
#include <vector>
#include <queue>
#include <unordered_map>
#include <string>
#include <cstdint>

using namespace std;

struct Node {
    unsigned char ch;
    uint64_t freq;
    Node *left, *right;

    Node(unsigned char c, uint64_t f)
        : ch(c), freq(f), left(nullptr), right(nullptr) {}

    Node(Node* l, Node* r)
        : ch(0), freq(l->freq + r->freq), left(l), right(r) {}
};

struct Compare {
    bool operator()(Node* a, Node* b) {
        return a->freq > b->freq;
    }
};

void buildCodes(Node* root, string code,
                unordered_map<unsigned char, string>& codes) {
    if (!root) return;

    if (!root->left && !root->right) {
        codes[root->ch] = code.empty() ? "0" : code;
        return;
    }

    buildCodes(root->left, code + "0", codes);
    buildCodes(root->right, code + "1", codes);
}

void deleteTree(Node* root) {
    if (!root) return;
    deleteTree(root->left);
    deleteTree(root->right);
    delete root;
}

Node* buildTree(const vector<uint64_t>& freq) {
    priority_queue<Node*, vector<Node*>, Compare> pq;

    for (int i = 0; i < 256; i++) {
        if (freq[i] > 0)
            pq.push(new Node((unsigned char)i, freq[i]));
    }

    if (pq.empty())
        return nullptr;

    while (pq.size() > 1) {
        Node* a = pq.top(); pq.pop();
        Node* b = pq.top(); pq.pop();
        pq.push(new Node(a, b));
    }

    return pq.top();
}

bool compressFile(const string& inputFile,
                  const string& outputFile) {

    ifstream in(inputFile, ios::binary);
    if (!in) {
        cerr << "Cannot open input file\n";
        return false;
    }

    vector<unsigned char> data;
    vector<uint64_t> freq(256, 0);

    char c;
    while (in.get(c)) {
        unsigned char uc = (unsigned char)c;
        data.push_back(uc);
        freq[uc]++;
    }

    Node* root = buildTree(freq);

    unordered_map<unsigned char, string> codes;
    buildCodes(root, "", codes);

    ofstream out(outputFile, ios::binary);
    if (!out) {
        cerr << "Cannot open output file\n";
        deleteTree(root);
        return false;
    }
    for (int i = 0; i < 256; i++)
        out.write(reinterpret_cast<char*>(&freq[i]), sizeof(uint64_t));

    unsigned char buffer = 0;
    int bitCount = 0;

    for (unsigned char ch : data) {
        const string& code = codes[ch];

        for (char bit : code) {
            buffer <<= 1;

            if (bit == '1')
                buffer |= 1;

            bitCount++;

            if (bitCount == 8) {
                out.put(buffer);
                buffer = 0;
                bitCount = 0;
            }
        }
    }

    if (bitCount > 0) {
        buffer <<= (8 - bitCount);
        out.put(buffer);
    }

    deleteTree(root);
    return true;
}

bool decompressFile(const string& inputFile,
                    const string& outputFile) {

    ifstream in(inputFile, ios::binary);
    if (!in) {
        cerr << "Cannot open compressed file\n";
        return false;
    }

    vector<uint64_t> freq(256);

    for (int i = 0; i < 256; i++)
        in.read(reinterpret_cast<char*>(&freq[i]), sizeof(uint64_t));

    uint64_t totalChars = 0;
    for (auto f : freq)
        totalChars += f;

    Node* root = buildTree(freq);

    ofstream out(outputFile, ios::binary);
    if (!out) {
        deleteTree(root);
        return false;
    }

    if (!root) {
        deleteTree(root);
        return true;
    }

    Node* current = root;
    uint64_t written = 0;

    char byte;

    while (in.get(byte) && written < totalChars) {
        unsigned char b = (unsigned char)byte;

        for (int i = 7; i >= 0 && written < totalChars; --i) {
            int bit = (b >> i) & 1;

            current = bit ? current->right : current->left;

            if (!current->left && !current->right) {
                out.put(current->ch);
                written++;
                current = root;
            }
        }
    }

    deleteTree(root);
    return true;
}

int main(int argc, char* argv[]) {
    if (argc != 4) {
        cout << "Usage:\n";
        cout << "  Compress:   huffman c input.txt output.huf\n";
        cout << "  Decompress: huffman d input.huf output.txt\n";
        return 1;
    }

    string mode = argv[1];

    if (mode == "c") {
        if (compressFile(argv[2], argv[3]))
            cout << "Compression complete\n";
    }
    else if (mode == "d") {
        if (decompressFile(argv[2], argv[3]))
            cout << "Decompression complete\n";
    }
    else {
        cerr << "Invalid mode\n";
        return 1;
    }

    return 0;
}