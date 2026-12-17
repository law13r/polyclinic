#pragma once
#include <concepts>
#include <cstddef>
#include <initializer_list>
#include <iostream>
#include <optional>
#include <type_traits>
#include <vector>
#include "IndexOutOfRangeException.h"

template <typename T>
class Collection {
private:
	std::vector<T> items;

	void checkIndex(std::size_t index) const;
public:
	using value_type = T;
	using size_type = std::size_t;
	using iterator = typename std::vector<T>::iterator;
	using const_iterator = typename std::vector<T>::const_iterator;

	Collection() = default;
	Collection(std::initializer_list<T> init);

	T& add(T item);

	template <typename... Args>
		requires std::constructible_from<T, Args...>
	T& emplace(Args&&... args);

	bool removeAt(size_type index);

	bool remove(const T& value) requires std::equality_comparable<T>;

	template <typename Pred>
		requires std::predicate<Pred&, const T&>
	size_type removeIf(Pred pred);

	void clear() noexcept;

	T& at(size_type index);
	const T& at(size_type index) const;
	T& operator[](size_type index);
	const T& operator[](size_type index) const;

	template <typename Pred>
		requires std::predicate<Pred&, const T&>
	std::optional<size_type> indexIf(Pred pred) const;

	std::optional<size_type> indexOf(const T& value) const requires std::equality_comparable<T>;
	bool contains(const T& value) const requires std::equality_comparable<T>;

	template <typename Pred>
		requires std::predicate<Pred&, const T&>
	T* findIf(Pred pred);

	template <typename Pred>
		requires std::predicate<Pred&, const T&>
	const T* findIf(Pred pred) const;

	template <typename Key, typename Proj>
		requires std::invocable<Proj&, const T&>
	T* findByKey(const Key& key, Proj proj);

	template <typename Key, typename Proj>
		requires std::invocable<Proj&, const T&>
	const T* findByKey(const Key& key, Proj proj) const;

	size_type size() const noexcept;
	bool empty() const noexcept;

	template <typename Printer>
		requires std::invocable<Printer&, std::ostream&, const T&>
	void print(std::ostream& os, Printer printer) const;

	void print(std::ostream& os = std::cout) const;

	iterator begin() noexcept;
	iterator end() noexcept;
	const_iterator begin() const noexcept;
	const_iterator end() const noexcept;
	const_iterator cbegin() const noexcept;
	const_iterator cend() const noexcept;
};

template <typename T>
std::ostream& operator<<(std::ostream& os, const Collection<T>& collection);

template <typename T, typename Pred>
	requires std::copy_constructible<T> && std::predicate<Pred&, const T&>
Collection<T> filter(const Collection<T>& source, Pred pred);

template <typename T, typename Pred>
	requires std::predicate<Pred&, const T&>
std::size_t countIf(const Collection<T>& source, Pred pred);

template <typename T, typename Proj>
	requires std::invocable<Proj&, const T&>
const T* maxBy(const Collection<T>& source, Proj proj);

template <typename T, typename Proj>
	requires std::invocable<Proj&, const T&>
const T* minBy(const Collection<T>& source, Proj proj);

template <typename T, typename Proj>
	requires std::invocable<Proj&, const T&>
Collection<std::decay_t<std::invoke_result_t<Proj&, const T&>>> mapTo(const Collection<T>& source, Proj proj);

#include "collection.tpp"