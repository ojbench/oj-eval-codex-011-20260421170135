#ifndef SJTU_PRIORITY_QUEUE_HPP
#define SJTU_PRIORITY_QUEUE_HPP

#include <cstddef>
#include <functional>
#include <utility>
#include "exceptions.hpp"

namespace sjtu {
/**
 * @brief a container like std::priority_queue which is a heap internal.
 * **Exception Safety**: The `Compare` operation might throw exceptions for certain data.
 * In such cases, any ongoing operation should be terminated, and the priority queue should be restored to its original state before the operation began.
 */
template<typename T, class Compare = std::less<T>>
class priority_queue {
private:
	struct Node {
    	T val;
    	Node *l, *r;
    	int dist; // null-path length for leftist heap
    	Node(const T &v) : val(v), l(nullptr), r(nullptr), dist(1) {}
    };

    Node *root = nullptr;
    size_t sz = 0;
    Compare cmp;

    static int npl(Node *x) { return x ? x->dist : 0; }

    // Merge two leftist heaps; may throw via Compare, must be exception safe for callers
    static Node* merge_nodes(Node *a, Node *b, Compare cmp) {
        if (!a) return b;
        if (!b) return a;
        // ensure a has the larger top (max-heap). We use cmp for less-than: if cmp(a.val,b.val) then b has higher priority
        if (cmp(a->val, b->val)) std::swap(a, b);
        // Merge b into a->r
        a->r = merge_nodes(a->r, b, cmp);
        // Maintain leftist property
        if (npl(a->l) < npl(a->r)) std::swap(a->l, a->r);
        a->dist = npl(a->r) + 1;
        return a;
    }

    static Node* clone(Node *x) {
        if (!x) return nullptr;
        Node *n = new Node(x->val);
        try {
            n->l = clone(x->l);
            n->r = clone(x->r);
        } catch (...) {
            delete n;
            throw;
        }
        n->dist = x->dist;
        return n;
    }

    static void destroy(Node *x) {
        if (!x) return;
        destroy(x->l);
        destroy(x->r);
        delete x;
    }

public:
public:
	/**
	 * @brief default constructor
	 */
	priority_queue() {}

	/**
	 * @brief copy constructor
	 * @param other the priority_queue to be copied
	 */
	priority_queue(const priority_queue &other) : root(nullptr), sz(0), cmp(other.cmp) {
        root = clone(other.root);
        sz = other.sz;
    }

	/**
	 * @brief deconstructor
	 */
	~priority_queue() { destroy(root); root = nullptr; sz = 0; }

	/**
	 * @brief Assignment operator
	 * @param other the priority_queue to be assigned from
	 * @return a reference to this priority_queue after assignment
	 */
	priority_queue &operator=(const priority_queue &other) {
        if (this == &other) return *this;
        // strong exception safety: clone first, then swap
        Node *newRoot = clone(other.root);
        size_t newSz = other.sz;
        destroy(root);
        root = newRoot;
        sz = newSz;
        cmp = other.cmp;
        return *this;
    }

	/**
	 * @brief get the top element of the priority queue.
	 * @return a reference of the top element.
	 * @throws container_is_empty if empty() returns true
	 */
	const T & top() const {
        if (!root) throw container_is_empty();
        return root->val;
    }

	/**
	 * @brief push new element to the priority queue.
	 * @param e the element to be pushed
	 */
	void push(const T &e) {
        Node *n = nullptr;
        try {
            n = new Node(e);
            // merge may throw via Compare; on throw, delete n and rethrow as runtime_error per spec
            Node *merged = merge_nodes(root, n, cmp);
            root = merged;
            ++sz;
        } catch (const runtime_error &) {
            if (n) { delete n; }
            // state should be unchanged; root untouched until successful merge returns
            throw;
        } catch (...) {
            if (n) { delete n; }
            // Convert compare exceptions to runtime_error as required
            throw runtime_error();
        }
    }

	/**
	 * @brief delete the top element from the priority queue.
	 * @throws container_is_empty if empty() returns true
	 */
	void pop() {
        if (!root) throw container_is_empty();
        Node *oldRoot = root;
        Node *left = root->l;
        Node *right = root->r;
        // Disconnect to avoid accidental use after exception
        oldRoot->l = oldRoot->r = nullptr;
        try {
            Node *merged = merge_nodes(left, right, cmp);
            // success: delete old root and set new root
            delete oldRoot;
            root = merged;
            --sz;
        } catch (const runtime_error &) {
            // restore state
            oldRoot->l = left;
            oldRoot->r = right;
            throw;
        } catch (...) {
            // restore and convert
            oldRoot->l = left;
            oldRoot->r = right;
            throw runtime_error();
        }
    }

	/**
	 * @brief return the number of elements in the priority queue.
	 * @return the number of elements.
	 */
	size_t size() const { return sz; }

	/**
	 * @brief check if the container is empty.
	 * @return true if it is empty, false otherwise.
	 */
	bool empty() const { return sz == 0; }

	/**
	 * @brief merge another priority_queue into this one.
	 * The other priority_queue will be cleared after merging.
	 * The complexity is at most O(logn).
	 * @param other the priority_queue to be merged.
	 */
	void merge(priority_queue &other) {
        if (this == &other) return; // merging self does nothing
        if (!other.root) return; // nothing to do
        Node *newRoot = nullptr;
        try {
            newRoot = merge_nodes(root, other.root, cmp);
            // success: adopt new root and size, clear other
            root = newRoot;
            sz += other.sz;
            other.root = nullptr;
            other.sz = 0;
        } catch (const runtime_error &) {
            // leave both intact; do not modify
            throw;
        } catch (...) {
            // leave both intact; convert
            throw runtime_error();
        }
    }
};

}

#endif
