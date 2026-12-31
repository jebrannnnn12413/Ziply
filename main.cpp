#include <bits/stdc++.h>
#include <filesystem>
using namespace std;
namespace fs = std::filesystem;

struct Node
{
    unsigned char ch;
    long long frequency;

    Node *left;
    Node *right;

    Node(unsigned char character, long long freq)
    {
        ch = character;
        frequency = freq;
        left = nullptr;
        right = nullptr;
    }
};

struct Compare
{
    bool operator()(Node *a, Node *b)
    {
        return a->frequency > b->frequency;
    }
};

void generateCodes(Node *root, string code, string codes[])
{
    if (root == nullptr)
    {
        return;
    }
    if (root->left == nullptr && root->right == nullptr)
    {
        if (code.empty())
        {
            code = "0";
        }
        codes[root->ch] = code;
        return;
    }
    generateCodes(root->left, code + '0', codes);
    generateCodes(root->right, code + '1', codes);
}

void serializeTree(Node *root, ofstream &out)
{
    if (root == nullptr)
    {
        return;
    }
    if (root->left == nullptr && root->right == nullptr)
    {
        out.put(1);
        out.put(static_cast<char>(root->ch));
        return;
    }
    out.put(0);
    serializeTree(root->left, out);
    serializeTree(root->right, out);
}

Node *deserializeTree(ifstream &in, vector<unique_ptr<Node>> &nodes)
{
    if (nodes.size() >= 511)
    {
        return nullptr;
    }

    char marker;

    if (!in.get(marker))
    {
        return nullptr;
    }

    if (marker == 1)
    {
        char ch;

        if (!in.get(ch))
        {
            return nullptr;
        }

        nodes.push_back(make_unique<Node>(static_cast<unsigned char>(ch), 0));

        return nodes.back().get();
    }

    if (marker != 0)
    {
        return nullptr;
    }
    nodes.push_back(make_unique<Node>('\0', 0));

    Node *parent = nodes.back().get();

    parent->left = deserializeTree(in, nodes);

    if (!parent->left)
    {
        return nullptr;
    }

    parent->right = deserializeTree(in, nodes);

    if (!parent->right)
    {
        return nullptr;
    }

    return parent;
}

int compressFile(const string &inputPath)
{
    char ch;
    long long count = 0;

    long long freq[256] = {0};
    priority_queue<Node *, vector<Node *>, Compare> minHeap;
    vector<unique_ptr<Node>> nodes;
    string codes[256];
    string encodedData = "";

    unsigned char buffer = 0;
    int bitCount = 0;
    vector<unsigned char> compressData;

    cout << "========Ziply========" << endl;
    cout << endl;
    ifstream file(inputPath, ios::binary);

    if (!file.is_open())
    {
        cout << "Error Opening File" << endl;
        cout << endl;
        return 1;
    }
    cout << "File Opened Successfully" << endl;
    cout << endl;

    while (file.get(ch))
    {
        count++;
        freq[static_cast<unsigned char>(ch)]++;
        cout << ch;
    }
    cout << endl;

    cout << "Original file size: " << count << " bytes" << endl;
    cout << "Original file size: " << count * 8 << " bits" << endl;
    cout << "Character frequencies: " << endl;
    for (int i = 0; i < 256; i++)
    {
        if (freq[i] > 0)
        {
            cout << static_cast<unsigned char>(i) << " : " << freq[i] << endl;
            nodes.push_back(make_unique<Node>(static_cast<unsigned char>(i), freq[i]));
            minHeap.push(nodes.back().get());
        }
    }
    auto tempHeap = minHeap;
    while (!tempHeap.empty())
    {
        cout << tempHeap.top()->ch << " : " << tempHeap.top()->frequency << endl;
        tempHeap.pop();
    }
    cout << "Original heap size: " << minHeap.size() << endl;
    cout << "Temporary heap size: " << tempHeap.size() << endl;

    while (minHeap.size() > 1)
    {
        Node *left = minHeap.top();
        minHeap.pop();
        Node *right = minHeap.top();
        minHeap.pop();
        long long combined_frequency = left->frequency + right->frequency;
        nodes.push_back(make_unique<Node>('\0', combined_frequency));
        Node *parent = nodes.back().get();
        parent->left = left;
        parent->right = right;
        minHeap.push(parent);
    }

    Node *root = nullptr;

    if (!minHeap.empty())
    {
        root = minHeap.top();
        cout << "Root Frequency: " << root->frequency << endl;
    }

    generateCodes(root, "", codes);

    cout << "Huffman codes: " << endl;

    for (int i = 0; i < 256; i++)
    {
        if (!codes[i].empty())
        {
            cout << static_cast<unsigned char>(i) << " : " << codes[i] << endl;
        }
    }
    file.clear();
    file.seekg(0, ios::beg);

    while (file.get(ch))
    {
        unsigned char index = static_cast<unsigned char>(ch);
        encodedData += codes[index];
    }

    cout << "Encoded data: " << encodedData << endl;
    cout << "Encoded bits: " << encodedData.size() << endl;

    for (char bit : encodedData)
    {
        buffer = (buffer << 1) | (bit - '0');
        bitCount++;

        if (bitCount == 8)
        {
            compressData.push_back(buffer);
            buffer = 0;
            bitCount = 0;
        }
    }
    if (bitCount > 0)
    {
        buffer = buffer << (8 - bitCount);
        compressData.push_back(buffer);
    }
    cout << "Packed data size: " << compressData.size() << endl;
    for (unsigned char byteValue : compressData)
    {
        cout << bitset<8>(byteValue) << endl;
    }

    fs::path outputPath = inputPath;
    outputPath += ".ziply";

    if (fs::exists(outputPath))
    {
        cout << "Output file already exists" << endl;
        return 1;
    }
    ofstream out(outputPath, ios::binary);

    if (!out.is_open())
    {
        cout << "Error creating compressed file" << endl;
        return 1;
    }

    out.write("ZPL1", 4);

    uint64_t originalSize = count;

    for (int i = 0; i < 8; i++)
    {
        unsigned char value = originalSize & 0xFF;
        out.put(static_cast<char>(value));
        originalSize >>= 8;
    }
    serializeTree(root, out);

    for (unsigned char byteValue : compressData)
    {
        out.put(static_cast<char>(byteValue));
    }

    out.close();

    if (!out)
    {
        cout << "Error writing compressed file" << endl;
        return 1;
    }

    cout << "\nFile compressed successfully" << endl;
    cout << "Output file :" << outputPath << endl;

    file.close();

    return 0;
}

int decompressFile(const string &inputPath)
{
    char signature[4];
    uint64_t originalSize = 0;

    vector<unique_ptr<Node>> nodes;

    ifstream in(inputPath, ios::binary);

    if (!in.is_open())
    {
        cout << "Error opening file" << endl;
        return 1;
    }

    if (!in.read(signature, 4))
    {
        cout << "Error reading Ziply signature" << endl;
        return 1;
    }

    if (string(signature, 4) != "ZPL1")
    {
        cout << "Invalid Ziply file" << endl;
        return 1;
    }

    cout << "Ziply signature verified successfully" << endl;

    for (int i = 0; i < 8; i++)
    {
        char byteValue;

        if (!in.get(byteValue))
        {
            cout << "Error reading original file size" << endl;
            return 1;
        }
        uint64_t value = static_cast<unsigned char>(byteValue);

        originalSize |= value << (8 * i);
    }

    cout << "Original file size:" << originalSize << " bytes " << endl;

    Node *root = nullptr;

    if (originalSize > 0)
    {
        root = deserializeTree(in, nodes);

        if (root == nullptr)
        {
            cout << "invalid Huffman tree" << endl;
            return 1;
        }

        cout << "Huffman tree reconstructed successfully" << endl;
    }

    cout << "Total nodes: " << nodes.size() << endl;

    fs::path archive(inputPath);
    fs::path folder = archive.parent_path();
    fs::path filename = "restored_" + archive.stem().string();

    fs::path outputPath = folder / filename;

    fs::path tempPath = outputPath;
    tempPath += ".part";

    if (fs::exists(outputPath) || fs::exists(tempPath))
    {
        cout << "Output file already exists" << endl;
        return 1;
    }

    ofstream restored(tempPath, ios::binary);

    if (!restored.is_open())
    {
        cout << "Error creating temporary file" << endl;
        return 1;
    }

    Node *current = root;
    uint64_t decodedCount = 0;
    char byteValue;

    while (decodedCount < originalSize && in.get(byteValue))
    {
        unsigned char value(byteValue);

        for (int i = 7; i >= 0 && decodedCount < originalSize; i--)
        {
            int bit = (value >> i) & 1;

            if (current->left == nullptr && current->right == nullptr)
            {
                if (bit != 0)
                {
                    cout << "Invalid single character code" << endl;
                    return 1;
                }
            }
            else if (bit == 0)
            {
                current = current->left;
            }
            else
            {
                current = current->right;
            }

            if (current->left == nullptr && current->right == nullptr)
            {
                restored.put(static_cast<char>(current->ch));
                decodedCount++;

                current = root;
            }
        }
    }
    cout << endl;

    if (decodedCount != originalSize)
    {
        cout << "Incomplete compressed data" << endl;
        return 1;
    }

    restored.close();

    if (!restored)
    {
        cout << "Error writing restored file" << endl;
        return 1;
    }
    error_code ec;

    filesystem::rename(tempPath, outputPath, ec);

    if (ec)
    {
        cout << "Error renaming file: " << ec.message() << endl;
        return 1;
    }

    cout << "File decompressed successfully!" << endl;
    cout << "Output file: " << outputPath << endl;
    return 0;
}

int main()
{
    int choice;
    string inputPath;

    cout << "================================" << endl;
    cout << "             ZIPLY              " << endl;
    cout << "     File compression tool      " << endl;
    cout << "================================" << endl;
    cout << endl;

    cout << "1. Compress File" << endl;
    cout << "2. Decompress File" << endl;
    cout << "3.Exit" << endl;
    cout << endl;

    cout << "Enter your choice: " << endl;

    if (!(cin >> choice))
    {
        cout << "Please enter a valid number" << endl;
        return 1;
    }

    switch (choice)
    {
    case 1:
        cout << "Enter file path: ";
        getline(cin >> ws, inputPath);

        return compressFile(inputPath);
    case 2:
        cout << "Enter file path: ";
        getline(cin >> ws, inputPath);
        return decompressFile(inputPath);
    case 3:
        cout << "Exited successfully" << endl;
        break;
    default:
        cout << "Invalid choice. Select 1, 2 or 3" << endl;
        return 1;
    }
    return 0;
}