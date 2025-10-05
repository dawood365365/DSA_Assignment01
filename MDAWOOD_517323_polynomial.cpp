#include "polynomial.h"
#include <map>
#include <algorithm>
#include <sstream>
#include <iostream>
using namespace std;

// Node class representing a single term in the linked list polynomial
class Node {
 public:
     int coefficient;
     int exponent;
     Node* next;
    
    Node(int c, int e) : coefficient(c), exponent(e), next(nullptr) {}
};

// Global map to associate each Polynomial object with its linked list head
static map<const Polynomial*, Node*> polynomialData;

// Returns a reference to the head pointer for a given polynomial
Node*& getHead(const Polynomial* p) {
    return polynomialData[p];
}

// Creates a deep copy of the given linked list and returns the new head
Node* copyList(Node* source) {
    if (!source) return nullptr;
    
    Node* newHead = new Node(source->coefficient, source->exponent);
    Node* current = newHead;
    Node* sourcePtr = source->next;
    
    while (sourcePtr) {
        current->next = new Node(sourcePtr->coefficient, sourcePtr->exponent);
        current = current->next;
        sourcePtr = sourcePtr->next;
    }
    
    return newHead;
}

// Deletes all nodes in a linked list to free memory
void deleteList(Node*& h) {
    while (h) {
        Node* temp = h;
        h = h->next;
        delete temp;
    }
}

// Merges like terms, removes zero coefficients, and orders the list by exponents (descending)
void simplify(Node*& h) {
    if (!h) return;

    // Sort nodes by exponent in descending order using bubble sort
    bool swapped;
    do {
        swapped = false;
        Node* current = h;
        
        while (current && current->next) {
            if (current->exponent < current->next->exponent) {
                swap(current->coefficient, current->next->coefficient);
                swap(current->exponent, current->next->exponent);
                swapped = true;
            }
            current = current->next;
        }
    } while (swapped);

    // Combine nodes with the same exponent
    Node* current = h;
    while (current && current->next) {
        if (current->exponent == current->next->exponent) {
            current->coefficient += current->next->coefficient;
            Node* temp = current->next;
            current->next = current->next->next;
            delete temp;
        } else {
            current = current->next;
        }
    }

    // Remove any leading zero-coefficient nodes
    while (h && h->coefficient == 0) {
        Node* temp = h;
        h = h->next;
        delete temp;
    }

    // Remove internal zero-coefficient nodes
    if (h) {
        current = h;
        while (current->next) {
            if (current->next->coefficient == 0) {
                Node* temp = current->next;
                current->next = current->next->next;
                delete temp;
            } else {
                current = current->next;
            }
        }
    }
}

// Inserts a new term into the polynomial and simplifies it
void Polynomial::insertTerm(int coefficient, int exponent) {
    if (coefficient == 0 || exponent < 0) return;
    
    Node*& head = getHead(this);
    Node* newNode = new Node(coefficient, exponent);
    newNode->next = head;
    head = newNode;
    
    simplify(head);
}

// Converts the polynomial to a human-readable string format
string Polynomial::toString() const {
    Node* head = getHead(this);
    if (!head) return "0";

    ostringstream oss;
    Node* current = head;
    bool first = true;

    while (current) {
        // Handle sign formatting
        if (first) {
            if (current->coefficient < 0) {
                oss << "-";
            }
            first = false;
        } else {
            if (current->coefficient > 0) {
                oss << " + ";
            } else {
                oss << " - ";
            }
        }

        // Display coefficient (skip 1 for non-constant terms)
        int absCoef = abs(current->coefficient);
        if (absCoef != 1 || current->exponent == 0) {
            oss << absCoef;
        }

        // Display variable and exponent
        if (current->exponent > 0) {
            oss << "x";
        }
        if (current->exponent > 1) {
            oss << "^" << current->exponent;
        }

        current = current->next;
    }
    return oss.str();
}

// Adds two polynomials and returns the resulting polynomial
Polynomial Polynomial::add(const Polynomial &other) const {
    Polynomial result;
    Node*& resultHead = getHead(&result);
    
    // Copy all terms from the first polynomial
    Node* current = getHead(this);
    while (current) {
        Node* newNode = new Node(current->coefficient, current->exponent);
        newNode->next = resultHead;
        resultHead = newNode;
        current = current->next;
    }
    
    // Copy all terms from the second polynomial
    current = getHead(&other);
    while (current) {
        Node* newNode = new Node(current->coefficient, current->exponent);
        newNode->next = resultHead;
        resultHead = newNode;
        current = current->next;
    }
    
    simplify(resultHead);
    return result;
}

// Multiplies two polynomials and returns the resulting polynomial
Polynomial Polynomial::multiply(const Polynomial &other) const {
    Polynomial result;
    Node*& resultHead = getHead(&result);
    
    Node* current1 = getHead(this);
    while (current1) {
        Node* current2 = getHead(&other);
        while (current2) {
            Node* newNode = new Node(
                current1->coefficient * current2->coefficient, 
                current1->exponent + current2->exponent
            );
            newNode->next = resultHead;
            resultHead = newNode;
            current2 = current2->next;
        }
        current1 = current1->next;
    }
    
    simplify(resultHead);
    return result;
}

// Computes and returns the derivative of the polynomial
Polynomial Polynomial::derivative() const {
    Polynomial result;
    Node*& resultHead = getHead(&result);
    
    Node* current = getHead(this);
    while (current) {
        if (current->exponent != 0) {
            Node* newNode = new Node(
                current->coefficient * current->exponent, 
                current->exponent - 1
            );
            newNode->next = resultHead;
            resultHead = newNode;
        }
        current = current->next;
    }
    
    simplify(resultHead);
    return result;
}

// Demonstration of polynomial operations
int main() {
    Polynomial p1, p2, p3;

    // Create sample polynomials
    p1.insertTerm(1, 2);
    p1.insertTerm(5, 6);
    p1.insertTerm(-2, 4);
    p1.insertTerm(2, 0);
    p2.insertTerm(1, 3);
    p2.insertTerm(1, 0);

    // Creating sum
    Polynomial sum = p1.add(p2);

    p3.insertTerm(2, 1);

    //Creating Product
    Polynomial prod = sum.multiply(p3);

    //Creating Derivative
    Polynomial deriv = p1.derivative();

    // Displaying results
    cout << "p1.toString(): " << p1.toString() << endl;
    cout << "sum.toString(): " << sum.toString() << endl;
    cout << "product.toString(): " << prod.toString() << endl;
    cout << "derivative.toString(): " << deriv.toString() << endl;

    return 0;
}
