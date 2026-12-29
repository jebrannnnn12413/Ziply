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

int main()
{
    char ch;
    long long count = 0;

    long long freq[256] = {0};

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
            cout << (char)i << " : " << freq[i] << endl;
        }
    }

    file.close();

    return 0;
}