#ifndef SIMPLE_STRING_SIMPLESTRING_HPP
#define SIMPLE_STRING_SIMPLESTRING_HPP

#include <stdexcept>
#include <cstring>

class MyString {
    union {
        char* heap_ptr;
        char small_buffer[16];
    };
    size_t length_;
    size_t capacity_;

    char* data() { return capacity_ == 15 ? small_buffer : heap_ptr; }
    void release() { if (capacity_ != 15) delete[] heap_ptr; }

    static size_t sum(size_t a, size_t b) {
        if (b > static_cast<size_t>(-1) - 1 - a)
            throw std::length_error("MyString too large");
        return a + b;
    }

    void reallocate(size_t capacity) {
        char* next = new char[capacity + 1];
        std::memcpy(next, c_str(), length_ + 1);
        release();
        heap_ptr = next;
        capacity_ = capacity;
    }

public:
    MyString() : length_(0), capacity_(15) { small_buffer[0] = '\0'; }

    MyString(const char* s) : length_(std::strlen(s)), capacity_(15) {
        if (length_ > 15) {
            capacity_ = length_;
            heap_ptr = new char[capacity_ + 1];
        }
        std::memcpy(data(), s, length_ + 1);
    }

    MyString(const MyString& other) : length_(other.length_), capacity_(15) {
        if (length_ > 15) {
            capacity_ = other.capacity_;
            heap_ptr = new char[capacity_ + 1];
        }
        std::memcpy(data(), other.c_str(), length_ + 1);
    }

    MyString(MyString&& other) noexcept
        : length_(other.length_), capacity_(other.capacity_) {
        if (capacity_ == 15) std::memcpy(small_buffer, other.small_buffer, length_ + 1);
        else heap_ptr = other.heap_ptr;
        other.length_ = 0;
        other.capacity_ = 15;
        other.small_buffer[0] = '\0';
    }

    MyString& operator=(MyString&& other) noexcept {
        if (this == &other) return *this;
        release();
        length_ = other.length_;
        capacity_ = other.capacity_;
        if (capacity_ == 15) std::memcpy(small_buffer, other.small_buffer, length_ + 1);
        else heap_ptr = other.heap_ptr;
        other.length_ = 0;
        other.capacity_ = 15;
        other.small_buffer[0] = '\0';
        return *this;
    }

    MyString& operator=(const MyString& other) {
        if (this != &other) {
            MyString copy(other);
            *this = static_cast<MyString&&>(copy);
        }
        return *this;
    }

    ~MyString() { release(); }
    const char* c_str() const { return capacity_ == 15 ? small_buffer : heap_ptr; }
    size_t size() const { return length_; }
    size_t capacity() const { return length_ <= 15 ? 15 : capacity_; }

    void reserve(size_t requested) {
        if (requested <= capacity_) return;
        if (requested == static_cast<size_t>(-1))
            throw std::length_error("MyString too large");
        size_t grown = capacity_;
        while (grown < requested) {
            if (grown > (static_cast<size_t>(-1) - 1) / 2) {
                grown = requested;
                break;
            }
            grown *= 2;
        }
        reallocate(grown);
    }

    void resize(size_t new_size) {
        if (new_size <= 15 && capacity_ != 15) {
            char* old = heap_ptr;
            size_t kept = new_size < length_ ? new_size : length_;
            std::memcpy(small_buffer, old, kept);
            std::memset(small_buffer + kept, 0, new_size - kept + 1);
            delete[] old;
            capacity_ = 15;
        } else {
            reserve(new_size);
            if (new_size > length_) std::memset(data() + length_, 0, new_size - length_);
            data()[new_size] = '\0';
        }
        length_ = new_size;
        // Hysteresis avoids repeated allocations when the size oscillates.
        if (length_ > 15 && length_ <= capacity_ / 4)
            reallocate(length_ * 2);
    }

    char& operator[](size_t index) {
        if (index >= length_) throw std::out_of_range("MyString index");
        return data()[index];
    }
    const char& at(size_t index) const {
        if (index >= length_) throw std::out_of_range("MyString index");
        return c_str()[index];
    }

    MyString operator+(const MyString& rhs) const {
        MyString result;
        const size_t total = sum(length_, rhs.length_);
        result.reserve(total);
        std::memcpy(result.data(), c_str(), length_);
        std::memcpy(result.data() + length_, rhs.c_str(), rhs.length_ + 1);
        result.length_ = total;
        return result;
    }

    void append(const char* str) {
        const size_t extra = std::strlen(str);
        const size_t total = sum(length_, extra);
        if (total > capacity_) {
            // Copy both sources before freeing storage: str may alias this string.
            MyString next;
            next.reserve(total);
            std::memcpy(next.data(), c_str(), length_);
            std::memcpy(next.data() + length_, str, extra + 1);
            next.length_ = total;
            *this = static_cast<MyString&&>(next);
        } else {
            std::memmove(data() + length_, str, extra + 1);
            length_ = total;
        }
    }

    class const_iterator;
    class iterator {
        char* ptr_;
        friend class const_iterator;
    public:
        explicit iterator(char* p = nullptr) : ptr_(p) {}
        iterator& operator++() { ++ptr_; return *this; }
        iterator operator++(int) { iterator old = *this; ++*this; return old; }
        iterator& operator--() { --ptr_; return *this; }
        iterator operator--(int) { iterator old = *this; --*this; return old; }
        char& operator*() const { return *ptr_; }
        bool operator==(const iterator& rhs) const { return ptr_ == rhs.ptr_; }
        bool operator!=(const iterator& rhs) const { return !(*this == rhs); }
        bool operator==(const const_iterator& rhs) const;
        bool operator!=(const const_iterator& rhs) const;
    };
    class const_iterator {
        const char* ptr_;
        friend class iterator;
    public:
        explicit const_iterator(const char* p = nullptr) : ptr_(p) {}
        const_iterator(const iterator& it) : ptr_(it.ptr_) {}
        const_iterator& operator++() { ++ptr_; return *this; }
        const_iterator operator++(int) { const_iterator old = *this; ++*this; return old; }
        const_iterator& operator--() { --ptr_; return *this; }
        const_iterator operator--(int) { const_iterator old = *this; --*this; return old; }
        const char& operator*() const { return *ptr_; }
        bool operator==(const const_iterator& rhs) const { return ptr_ == rhs.ptr_; }
        bool operator!=(const const_iterator& rhs) const { return !(*this == rhs); }
        bool operator==(const iterator& rhs) const { return ptr_ == rhs.ptr_; }
        bool operator!=(const iterator& rhs) const { return !(*this == rhs); }
    };
    iterator begin() { return iterator(data()); }
    iterator end() { return iterator(data() + length_); }
    const_iterator cbegin() const { return const_iterator(c_str()); }
    const_iterator cend() const { return const_iterator(c_str() + length_); }
    const_iterator begin() const { return cbegin(); }
    const_iterator end() const { return cend(); }
};

inline bool MyString::iterator::operator==(const const_iterator& rhs) const {
    return ptr_ == rhs.ptr_;
}
inline bool MyString::iterator::operator!=(const const_iterator& rhs) const {
    return !(*this == rhs);
}
#endif
