#include <bits/stdc++.h>
using namespace std;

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

int main()
{
    char ch;
    long long count = 0;

    long long freq[256] = {0};
    priority_queue<Node *, vector<Node *>, Compare> minHeap;
    vector<unique_ptr<Node>> nodes;

    cout << "========Ziply========" << endl;
    cout << endl;
    ifstream file("sample.txt", ios::binary);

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

    file.close();

    return 0;
}