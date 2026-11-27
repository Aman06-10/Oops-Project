#ifndef RELIEFOPS_DISPATCH_PRIORITYDISPATCHQUEUE_HPP
#define RELIEFOPS_DISPATCH_PRIORITYDISPATCHQUEUE_HPP

#include <algorithm>
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <vector>

namespace ReliefOps {
namespace Dispatch {

// [Unit IV] Header-only template container built on std::vector + std::push_heap/pop_heap
/// Priority queue parameterized by element type and strict-weak-ordering comparator.
template <typename T, typename Compare = std::less<T> >
class PriorityDispatchQueue {
public:
    typedef T value_type;
    typedef Compare compare_type;

    /// Constructs an empty PriorityDispatchQueue with an optional comparator instance.
    explicit PriorityDispatchQueue(const Compare& comp = Compare()) : heap_(), comp_(comp) {}

    /// Inserts an item into the queue and restores the heap invariant.
    void push(const T& item) {
        heap_.push_back(item);
        std::push_heap(heap_.begin(), heap_.end(), comp_);
    }

    /// Removes the highest-priority item; throws std::out_of_range if empty.
    void pop() {
        if (heap_.empty()) {
            throw std::out_of_range("PriorityDispatchQueue::pop() called on empty queue");
        }
        std::pop_heap(heap_.begin(), heap_.end(), comp_);
        heap_.pop_back();
    }

    /// Returns a const reference to the highest-priority item; throws std::out_of_range if empty.
    const T& top() const {
        if (heap_.empty()) {
            throw std::out_of_range("PriorityDispatchQueue::top() called on empty queue");
        }
        return heap_.front();
    }

    /// Returns true when no items are queued.
    bool empty() const noexcept {
        return heap_.empty();
    }

    /// Returns the number of queued items.
    std::size_t size() const noexcept {
        return heap_.size();
    }

    /// Returns read-only access to the underlying heap vector.
    const std::vector<T>& underlying() const noexcept {
        return heap_;
    }

private:
    std::vector<T> heap_;
    Compare comp_;
};

}  // namespace Dispatch
}  // namespace ReliefOps

#endif  // RELIEFOPS_DISPATCH_PRIORITYDISPATCHQUEUE_HPP
