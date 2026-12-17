#ifndef COLLECTION_CPP
#define COLLECTION_CPP
// Definitions of the templates declared in collection.h.
// This file is pulled in by collection.h, so every translation unit that uses Collection
// sees the definitions. The include guard makes it harmless if the file is also compiled
// on its own (it then produces no code: nothing is instantiated here).
#include "collection.h"
#include <algorithm>
#include <functional>
#include <memory>
#include <ranges>
#include <stdexcept>
#include <string>
#include <utility>

namespace collection_detail {
	template <typename T>
	struct is_smart_ptr : std::false_type {};

	template <typename U>
	struct is_smart_ptr<std::shared_ptr<U>> : std::true_type {};

	template <typename U, typename D>
	struct is_smart_ptr<std::unique_ptr<U, D>> : std::true_type {};

	// Default element output: smart pointers are dereferenced (an empty one prints "<null>"),
	// everything else goes straight to operator<<.
	template <typename T>
	void writeItem(std::ostream& os, const T& item) {
		if constexpr (is_smart_ptr<T>::value) {
			if (item)
				writeItem(os, *item);
			else
				os << "<null>";
		}
		else {
			static_assert(requires { os << item; },
				"Collection::print: element type needs operator<< (or pass a custom printer)");
			os << item;
		}
	}
}

// ---------------------------------------------------------------------------
// Collection<T>
// ---------------------------------------------------------------------------

template <typename T>
void Collection<T>::checkIndex(std::size_t index) const {
	if (index >= items.size())
		throw IndexOutOfRangeException("Collection", static_cast<long long>(index), items.size());
}

template <typename T>
Collection<T>::Collection(std::initializer_list<T> init) : items(init) {}

// ---- adding ----

template <typename T>
T& Collection<T>::add(T item) {
	return items.emplace_back(std::move(item));
}

template <typename T>
template <typename... Args>
	requires std::constructible_from<T, Args...>
T& Collection<T>::emplace(Args&&... args) {
	return items.emplace_back(std::forward<Args>(args)...);
}

// ---- removing ----

template <typename T>
bool Collection<T>::removeAt(size_type index) {
	checkIndex(index);
	items.erase(items.begin() + static_cast<std::ptrdiff_t>(index));
	return true;
}

template <typename T>
bool Collection<T>::remove(const T& value) requires std::equality_comparable<T> {
	const auto index = indexOf(value);
	return index.has_value() && removeAt(*index);
}

template <typename T>
template <typename Pred>
	requires std::predicate<Pred&, const T&>
typename Collection<T>::size_type Collection<T>::removeIf(Pred pred) {
	const auto tail = std::ranges::remove_if(items, pred);
	const auto removed = static_cast<size_type>(tail.size());
	items.erase(tail.begin(), tail.end());
	return removed;
}

template <typename T>
void Collection<T>::clear() noexcept {
	items.clear();
}

// ---- access by index ----

template <typename T>
T& Collection<T>::at(size_type index) {
	checkIndex(index);
	return items[index];
}

template <typename T>
const T& Collection<T>::at(size_type index) const {
	checkIndex(index);
	return items[index];
}

template <typename T>
T& Collection<T>::operator[](size_type index) {
	return items[index];
}

template <typename T>
const T& Collection<T>::operator[](size_type index) const {
	return items[index];
}

// ---- search ----

template <typename T>
template <typename Pred>
	requires std::predicate<Pred&, const T&>
std::optional<typename Collection<T>::size_type> Collection<T>::indexIf(Pred pred) const {
	const auto it = std::ranges::find_if(items, pred);
	if (it == items.end())
		return std::nullopt;
	return static_cast<size_type>(it - items.begin());
}

template <typename T>
std::optional<typename Collection<T>::size_type> Collection<T>::indexOf(const T& value) const requires std::equality_comparable<T> {
	return indexIf([&value](const T& item) { return item == value; });
}

template <typename T>
bool Collection<T>::contains(const T& value) const requires std::equality_comparable<T> {
	return indexOf(value).has_value();
}

template <typename T>
template <typename Pred>
	requires std::predicate<Pred&, const T&>
T* Collection<T>::findIf(Pred pred) {
	const auto index = indexIf(std::move(pred));
	return index.has_value() ? &items[*index] : nullptr;
}

template <typename T>
template <typename Pred>
	requires std::predicate<Pred&, const T&>
const T* Collection<T>::findIf(Pred pred) const {
	const auto index = indexIf(std::move(pred));
	return index.has_value() ? &items[*index] : nullptr;
}

template <typename T>
template <typename Key, typename Proj>
	requires std::invocable<Proj&, const T&>
T* Collection<T>::findByKey(const Key& key, Proj proj) {
	return findIf([&key, &proj](const T& item) { return std::invoke(proj, item) == key; });
}

template <typename T>
template <typename Key, typename Proj>
	requires std::invocable<Proj&, const T&>
const T* Collection<T>::findByKey(const Key& key, Proj proj) const {
	return findIf([&key, &proj](const T& item) { return std::invoke(proj, item) == key; });
}

// ---- state ----

template <typename T>
typename Collection<T>::size_type Collection<T>::size() const noexcept {
	return items.size();
}

template <typename T>
bool Collection<T>::empty() const noexcept {
	return items.empty();
}

// ---- output ----

template <typename T>
template <typename Printer>
	requires std::invocable<Printer&, std::ostream&, const T&>
void Collection<T>::print(std::ostream& os, Printer printer) const {
	if (items.empty()) {
		os << "List is empty...\n";
		return;
	}
	size_type number = 1;
	for (const auto& item : items) {
		os << number++ << ". ";
		printer(os, item);
		os << '\n';
	}
}

template <typename T>
void Collection<T>::print(std::ostream& os) const {
	print(os, [](std::ostream& out, const T& item) { collection_detail::writeItem(out, item); });
}

template <typename T>
std::ostream& operator<<(std::ostream& os, const Collection<T>& collection) {
	collection.print(os);
	return os;
}

// ---- iteration ----

template <typename T>
typename Collection<T>::iterator Collection<T>::begin() noexcept {
	return items.begin();
}

template <typename T>
typename Collection<T>::iterator Collection<T>::end() noexcept {
	return items.end();
}

template <typename T>
typename Collection<T>::const_iterator Collection<T>::begin() const noexcept {
	return items.begin();
}

template <typename T>
typename Collection<T>::const_iterator Collection<T>::end() const noexcept {
	return items.end();
}

template <typename T>
typename Collection<T>::const_iterator Collection<T>::cbegin() const noexcept {
	return items.cbegin();
}

template <typename T>
typename Collection<T>::const_iterator Collection<T>::cend() const noexcept {
	return items.cend();
}

// ---------------------------------------------------------------------------
// Generic functions
// ---------------------------------------------------------------------------

template <typename T, typename Pred>
	requires std::copy_constructible<T> && std::predicate<Pred&, const T&>
Collection<T> filter(const Collection<T>& source, Pred pred) {
	Collection<T> result;
	for (const auto& item : source)
		if (std::invoke(pred, item))
			result.add(item);
	return result;
}

template <typename T, typename Pred>
	requires std::predicate<Pred&, const T&>
std::size_t countIf(const Collection<T>& source, Pred pred) {
	return static_cast<std::size_t>(std::ranges::count_if(source, pred));
}

template <typename T, typename Proj>
	requires std::invocable<Proj&, const T&>
const T* maxBy(const Collection<T>& source, Proj proj) {
	const auto it = std::ranges::max_element(source, std::less<>{}, proj);
	return it == source.end() ? nullptr : &*it;
}

template <typename T, typename Proj>
	requires std::invocable<Proj&, const T&>
const T* minBy(const Collection<T>& source, Proj proj) {
	const auto it = std::ranges::min_element(source, std::less<>{}, proj);
	return it == source.end() ? nullptr : &*it;
}

template <typename T, typename Proj>
	requires std::invocable<Proj&, const T&>
Collection<std::decay_t<std::invoke_result_t<Proj&, const T&>>> mapTo(const Collection<T>& source, Proj proj) {
	Collection<std::decay_t<std::invoke_result_t<Proj&, const T&>>> result;
	for (const auto& item : source)
		result.add(std::invoke(proj, item));
	return result;
}

#endif