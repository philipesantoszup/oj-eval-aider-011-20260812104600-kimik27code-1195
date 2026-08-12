#ifndef SJTU_PRIORITY_QUEUE_HPP
#define SJTU_PRIORITY_QUEUE_HPP

#include <cstddef>
#include <functional>
#include "exceptions.hpp"

namespace sjtu {

template<typename T, class Compare = std::less<T>>
class priority_queue {
private:
	struct Node {
		T data;
		Node *left;
		Node *right;
		int dist;
		Node(const T &v) : data(v), left(nullptr), right(nullptr), dist(0) {}
	};

	template<class U>
	struct SimpleStack {
		U *data;
		size_t cap;
		size_t sz;
		SimpleStack() : data(nullptr), cap(0), sz(0) {}
		~SimpleStack() { delete[] data; }
		void push(const U &v) {
			if (sz == cap) grow();
			data[sz++] = v;
		}
		void pop() { --sz; }
		U & top() { return data[sz - 1]; }
		bool empty() const { return sz == 0; }
		void grow() {
			size_t newcap = cap ? cap * 2 : 64;
			U *nd = new U[newcap];
			for (size_t i = 0; i < sz; ++i) nd[i] = data[i];
			delete[] data;
			data = nd;
			cap = newcap;
		}
	};

	struct Log {
		struct Snap {
			Node *node;
			Node *oldL;
			Node *oldR;
			int oldD;
		};
		// Leftist heap merge path length is O(log n); 128 is plenty.
		static const int CAPACITY = 128;
		Snap snaps[CAPACITY];
		int cnt;
		Log() : cnt(0) {}
		void push(Node *n, Node *l, Node *r, int d) {
			snaps[cnt++] = {n, l, r, d};
		}
		void rollback() {
			for (int i = cnt - 1; i >= 0; --i) {
				snaps[i].node->left = snaps[i].oldL;
				snaps[i].node->right = snaps[i].oldR;
				snaps[i].node->dist = snaps[i].oldD;
			}
			cnt = 0;
		}
		void clear() { cnt = 0; }
	};

	Node *root;
	size_t current_size;
	Compare cmp;
	Log log;

	static void clear(Node *r) {
		if (!r) return;
		struct Frame { Node *node; int state; };
		SimpleStack<Frame> st;
		st.push({r, 0});
		while (!st.empty()) {
			Frame &f = st.top();
			if (f.state == 0) {
				f.state = 1;
				if (f.node->left) st.push({f.node->left, 0});
			} else if (f.state == 1) {
				f.state = 2;
				if (f.node->right) st.push({f.node->right, 0});
			} else {
				delete f.node;
				st.pop();
			}
		}
	}

	static Node* copyTree(Node *src) {
		if (!src) return nullptr;
		Node *newRoot = nullptr;
		try {
			newRoot = new Node(src->data);
			struct Frame { Node *s; Node *d; int state; };
			SimpleStack<Frame> st;
			st.push({src, newRoot, 0});
			while (!st.empty()) {
				Frame &f = st.top();
				if (f.state == 0) {
					f.state = 1;
					if (f.s->left) {
						Node *child = new Node(f.s->left->data);
						f.d->left = child;
						st.push({f.s->left, child, 0});
					}
				} else if (f.state == 1) {
					f.state = 2;
					if (f.s->right) {
						Node *child = new Node(f.s->right->data);
						f.d->right = child;
						st.push({f.s->right, child, 0});
					}
				} else {
					st.pop();
				}
			}
		} catch (...) {
			clear(newRoot);
			throw;
		}
		return newRoot;
	}

	Node* merge(Node *a, Node *b, Log &log) {
		if (!a) return b;
		if (!b) return a;
		if (cmp(a->data, b->data)) {
			Node *t = a; a = b; b = t;
		}
		log.push(a, a->left, a->right, a->dist);
		a->right = merge(a->right, b, log);
		if (!a->left || (a->right && a->left->dist < a->right->dist)) {
			Node *t = a->left;
			a->left = a->right;
			a->right = t;
		}
		if (a->right) a->dist = a->right->dist + 1;
		else a->dist = 0;
		return a;
	}

public:
	priority_queue() : root(nullptr), current_size(0), cmp(), log() {}

	priority_queue(const priority_queue &other)
		: root(nullptr), current_size(0), cmp(other.cmp), log() {
		root = copyTree(other.root);
		current_size = other.current_size;
	}

	~priority_queue() { clear(root); }

	priority_queue &operator=(const priority_queue &other) {
		if (this == &other) return *this;
		Node *newRoot = copyTree(other.root);
		clear(root);
		root = newRoot;
		current_size = other.current_size;
		cmp = other.cmp;
		log.clear();
		return *this;
	}

	const T & top() const {
		if (empty()) throw container_is_empty();
		return root->data;
	}

	void push(const T &e) {
		log.clear();
		Node *node = new Node(e);
		try {
			root = merge(root, node, log);
		} catch (...) {
			log.rollback();
			delete node;
			throw runtime_error();
		}
		++current_size;
	}

	void pop() {
		if (empty()) throw container_is_empty();
		Node *old = root;
		log.clear();
		try {
			root = merge(root->left, root->right, log);
		} catch (...) {
			log.rollback();
			throw runtime_error();
		}
		delete old;
		--current_size;
	}

	size_t size() const { return current_size; }

	bool empty() const { return current_size == 0; }

	void merge(priority_queue &other) {
		if (this == &other) return;
		log.clear();
		try {
			root = merge(root, other.root, log);
		} catch (...) {
			log.rollback();
			throw runtime_error();
		}
		other.root = nullptr;
		current_size += other.current_size;
		other.current_size = 0;
	}
};

}

#endif
