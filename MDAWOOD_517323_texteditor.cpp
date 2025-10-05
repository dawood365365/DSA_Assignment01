#include "texteditor.h"
#include <iostream>
#include <string>
using namespace std;

struct Node {
    char data;
    Node* prev;
    Node* next;
    Node(char c) : data(c), prev(nullptr), next(nullptr) {}
};

class EditorData {
public:
    Node* head;
    Node* tail;
    Node* cursor; // Points to the node *after* the cursor
    EditorData() : head(nullptr), tail(nullptr), cursor(nullptr) {}
};

static EditorData editor; // single text buffer instance

void TextEditor::insertChar(char c) {
    Node* newNode = new Node(c);

    if (!editor.head) { 
        // empty list
        editor.head = editor.tail = newNode;
        editor.cursor = nullptr; // cursor at end
    } else if (editor.cursor == editor.head) {
        // insert at very start
        newNode->next = editor.head;
        editor.head->prev = newNode;
        editor.head = newNode;
    } else if (editor.cursor == nullptr) {
        // insert at end
        newNode->prev = editor.tail;
        editor.tail->next = newNode;
        editor.tail = newNode;
    } else {
        // insert before cursor node
        Node* nextNode = editor.cursor;
        Node* prevNode = nextNode->prev;

        newNode->next = nextNode;
        newNode->prev = prevNode;
        nextNode->prev = newNode;

        if (prevNode)
            prevNode->next = newNode;
        else
            editor.head = newNode;
    }
}

void TextEditor::deleteChar() {
    if (!editor.head) return; // empty
    if (editor.cursor == editor.head) return; // cursor at start, nothing to delete

    Node* toDelete;

    if (editor.cursor == nullptr) {
        // delete last node
        toDelete = editor.tail;
        editor.tail = toDelete->prev;
        if (editor.tail)
            editor.tail->next = nullptr;
        else
            editor.head = nullptr;
    } else {
        toDelete = editor.cursor->prev;
        Node* prevNode = toDelete->prev;
        editor.cursor->prev = prevNode;
        if (prevNode)
            prevNode->next = editor.cursor;
        else
            editor.head = editor.cursor;
    }

    delete toDelete;
}

void TextEditor::moveLeft() {
    if (!editor.head) return;
    if (editor.cursor == editor.head) return;

    if (editor.cursor == nullptr)
        editor.cursor = editor.tail;
    else
        editor.cursor = editor.cursor->prev;
}

void TextEditor::moveRight() {
    if (!editor.head) return;
    if (editor.cursor == nullptr) return;

    editor.cursor = editor.cursor->next;
}

string TextEditor::getTextWithCursor() const {
    string result;
    Node* current = editor.head;

    while (current) {
        if (current == editor.cursor)
            result += '|';
        result += current->data;
        current = current->next;
    }

    if (editor.cursor == nullptr)
        result += '|'; // cursor at end

    return result;
}


int main() {
    TextEditor ed;

    //Sample outputs

    ed.insertChar('x');
    cout << "After insert 'x': " << ed.getTextWithCursor() << endl;
    ed.insertChar('y');
    cout << "After insert 'y': " << ed.getTextWithCursor() << endl;
    ed.moveLeft();
    cout << "After move left: " << ed.getTextWithCursor() << endl;
    ed.insertChar('z');
    cout << "After insert 'z': " << ed.getTextWithCursor() << endl;
    ed.deleteChar();
    cout << "After delete: " << ed.getTextWithCursor() << endl;
    ed.moveLeft();
    ed.moveLeft();
    cout << "After move left twice: " << ed.getTextWithCursor() << endl;
    ed.moveRight();
    ed.moveRight();
    cout << "After move right twice: " << ed.getTextWithCursor() << endl;
}
