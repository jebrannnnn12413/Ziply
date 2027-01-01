#include <bits/stdc++.h>
#include <filesystem>
#include <chrono>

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

    auto start = chrono::steady_clock::now();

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
    }
    cout << endl;
    for (int i = 0; i < 256; i++)
    {
        if (freq[i] > 0)
        {
            nodes.push_back(make_unique<Node>(static_cast<unsigned char>(i), freq[i]));
            minHeap.push(nodes.back().get());
        }
    }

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
    }

    generateCodes(root, "", codes);

    file.clear();
    file.seekg(0, ios::beg);

    while (file.get(ch))
    {
        unsigned char index = static_cast<unsigned char>(ch);
        encodedData += codes[index];
    }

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

    auto finish = chrono::steady_clock::now();

    chrono::duration<double, milli> elapsed = finish - start;

    error_code ec;

    uint64_t fSize = fs::file_size(outputPath, ec);

    if (ec)
    {
        cout << "Error calculating file size: " << ec.message() << endl;
        return 1;
    }

    if (count > 0 && fSize > 0)
    {
        double compressionRatio = static_cast<double>(count) / fSize;
        double spaceSaved = (1.0 - static_cast<double>(fSize) / count) * 100;
        cout << fixed << setprecision(2);

        cout << "======== Compression Summary ========" << endl;
        cout << endl;
        cout << "Original size: " << count << " bytes" << endl;
        cout << "Compressed size: " << fSize << " bytes" << endl;
        cout << "Compression ratio: " << compressionRatio << ":1" << endl;
        cout << "Space saved: " << spaceSaved << '%' << endl;
        cout << endl;
        cout << "=====================================" << endl;
    }
    else
    {
        cout << "Compression ratio: N/A" << endl;
        cout << "Space saved: N/A" << endl;
    }
    cout << fixed << setprecision(3);
    cout << "Compression time: " << elapsed.count() << " ms" << endl;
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

    auto start = chrono::steady_clock::now();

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
    }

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

    auto finish = chrono::steady_clock::now();
    chrono::duration<double, milli> elapsed = finish - start;

    cout << fixed << setprecision(3);
    cout << "Decompression time: " << elapsed.count() << " ms" << endl;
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
    cout << "3. Exit" << endl;
    cout << endl;

    cout << "Enter your choice: " << endl;

    if (!(cin >> choice))
    {
        cout << "Please enter a valid number" << endl;
        return 1;
    }

    if (choice == 1 || choice == 2)
    {
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        cout << "Enter file path: ";

        if (!getline(cin, inputPath))
        {
            return 1;
        }

        if (inputPath.size() >= 2 && inputPath.front() == '"' && inputPath.back() == '"')
        {
            inputPath = inputPath.substr(1, inputPath.size() - 2);
        }

        error_code ec;

        if (!fs::is_regular_file(inputPath, ec))
        {
            cout << "Please select a valid file." << endl;
            return 1;
        }
    }
    switch (choice)
    {
    case 1:
        return compressFile(inputPath);
    case 2:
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