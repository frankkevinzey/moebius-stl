#pragma once

#include "types.hpp"

#include <atomic>
#include <cassert>
#include <compare>
#include <concepts>
#include <cstddef>
#include <functional>
#include <utility>

namespace mstl
{

	template<typename T>
	class Ref;

	/// <summary>Base class for intrusively reference counted objects.</summary>
	/// <remarks>The counter lives inside the object. Instances are non-copyable and non-movable. Objects managed by <c>Ref</c> must be allocated with <c>new</c>.</remarks>
	class RefCounted
	{
	public:
		/// <summary>Copy construction is disabled.</summary>
		RefCounted(const RefCounted&) = delete;
		/// <summary>Copy assignment is disabled.</summary>
		RefCounted& operator=(const RefCounted&) = delete;

		/// <summary>Virtual destructor for deletion through a base pointer.</summary>
		virtual ~RefCounted() = default;

		/// <summary>Returns the current reference count.</summary>
		/// <returns>Number of references.</returns>
		/// <remarks>The value can be outdated immediately if other threads hold references.</remarks>
		[[nodiscard]] u32 CountedRefs() const noexcept { return m_RefCount.load(std::memory_order_relaxed); }

	protected:
		/// <summary>Initializes the counter with zero.</summary>
		RefCounted() = default;

	private:
		/// <summary>Atomically increments the reference count.</summary>
		void IncRefCount() const noexcept { m_RefCount.fetch_add(1, std::memory_order_relaxed); }

		/// <summary>Atomically decrements the reference count.</summary>
		/// <returns><see langword="true"/> if the last reference was released.</returns>
		[[nodiscard]] bool DecRefCount() const noexcept { return m_RefCount.fetch_sub(1, std::memory_order_acq_rel) == 1; }

		/// <summary>Number of <c>Ref</c> instances pointing to this object.</summary>
		mutable std::atomic<u32> m_RefCount = 0;

		template<typename T>
		friend class Ref;
	};

	/// <summary>Intrusive smart pointer with shared ownership.</summary>
	/// <typeparam name="T">Type derived from <see cref="RefCounted"/>.</typeparam>
	/// <remarks>The counter is thread-safe, a single <c>Ref</c> instance is not. Cyclic references are never released.</remarks>
	template<typename T>
	class Ref final
	{
	public:
		/// <summary>Creates an empty reference.</summary>
		Ref() noexcept = default;
		/// <summary>Creates an empty reference from <see langword="nullptr"/>.</summary>
		Ref(std::nullptr_t) noexcept {}
		/// <summary>Takes shared ownership of an object.</summary>
		/// <param name="instance">Object allocated with <c>new</c>, or <see langword="nullptr"/>.</param>
		explicit Ref(T* instance) noexcept : _ptr(instance) { Acquire(); }

		/// <summary>Copies a reference and increments the count.</summary>
		/// <param name="other">Source reference.</param>
		Ref(const Ref& other) noexcept : _ptr(other._ptr) { Acquire(); }
		/// <summary>Moves a reference without changing the count.</summary>
		/// <param name="other">Source reference, empty afterwards.</param>
		Ref(Ref&& other) noexcept : _ptr(std::exchange(other._ptr, nullptr)) {}

		/// <summary>Copies from a reference of a convertible type.</summary>
		/// <typeparam name="T2">Type convertible to <c>T</c>.</typeparam>
		/// <param name="other">Source reference.</param>
		template<typename T2> requires std::convertible_to<T2*, T*>
		Ref(const Ref<T2>& other) noexcept : _ptr(other._ptr) { Acquire(); }
		/// <summary>Moves from a reference of a convertible type.</summary>
		/// <typeparam name="T2">Type convertible to <c>T</c>.</typeparam>
		/// <param name="other">Source reference, empty afterwards.</param>
		template<typename T2> requires std::convertible_to<T2*, T*>
		Ref(Ref<T2>&& other) noexcept : _ptr(std::exchange(other._ptr, nullptr)) {}

		/// <summary>Releases the reference and deletes the object if it was the last one.</summary>
		~Ref() { Release(); }

		/// <summary>Assigns by copy-and-swap (copy, move, converting and <see langword="nullptr"/>).</summary>
		/// <param name="other">New value.</param>
		/// <returns>Reference to this instance.</returns>
		Ref& operator=(Ref other) noexcept
		{
			Swap(other);
			return *this;
		}

		/// <summary>Casts statically to another type.</summary>
		/// <typeparam name="T2">Target type.</typeparam>
		/// <returns>New reference of type <c>T2</c>.</returns>
		/// <remarks>The type is checked by <c>assert</c> in debug builds only.</remarks>
		template<typename T2>
		[[nodiscard]] Ref<T2> As() const noexcept
		{
			assert(!_ptr || dynamic_cast<T2*>(_ptr));
			return Ref<T2>(static_cast<T2*>(_ptr));
		}

		/// <summary>Casts dynamically to another type.</summary>
		/// <typeparam name="T2">Target type.</typeparam>
		/// <returns>New reference, empty if the object is not a <c>T2</c>.</returns>
		template<typename T2>
		[[nodiscard]] Ref<T2> TryAs() const noexcept { return Ref<T2>(dynamic_cast<T2*>(_ptr)); }

		/// <summary>Checks whether an object is referenced.</summary>
		/// <returns><see langword="true"/> if not empty.</returns>
		[[nodiscard]] explicit operator bool() const noexcept { return _ptr != nullptr; }

		/// <summary>Accesses members of the object.</summary>
		/// <returns>Pointer to the object.</returns>
		/// <remarks>The reference must not be empty.</remarks>
		T* operator->() const noexcept { assert(_ptr); return _ptr; }
		/// <summary>Dereferences the object.</summary>
		/// <returns>Reference to the object.</returns>
		/// <remarks>The reference must not be empty.</remarks>
		T& operator*() const noexcept { assert(_ptr); return *_ptr; }
		/// <summary>Returns the raw pointer without transferring ownership.</summary>
		/// <returns>Stored pointer or <see langword="nullptr"/>.</returns>
		[[nodiscard]] T* Raw() const noexcept { return _ptr; }

		/// <summary>Releases the current object and takes a new one.</summary>
		/// <param name="instance">New object or <see langword="nullptr"/>.</param>
		void Reset(T* instance = nullptr) noexcept { Ref(instance).Swap(*this); }
		/// <summary>Exchanges the objects of two references.</summary>
		/// <param name="other">Reference to swap with.</param>
		void Swap(Ref& other) noexcept { std::swap(_ptr, other._ptr); }

		/// <summary>Compares the addresses of two referenced objects.</summary>
		/// <typeparam name="T2">Type of the other reference.</typeparam>
		/// <param name="other">Right operand.</param>
		/// <returns><see langword="true"/> if both point to the same address.</returns>
		template<typename T2>
		[[nodiscard]] bool operator==(const Ref<T2>& other) const noexcept { return _ptr == other.Raw(); }
		/// <summary>Checks for an empty reference.</summary>
		/// <returns><see langword="true"/> if empty.</returns>
		[[nodiscard]] bool operator==(std::nullptr_t) const noexcept { return _ptr == nullptr; }
		/// <summary>Orders references by address.</summary>
		/// <param name="other">Right operand.</param>
		/// <returns>Three-way comparison result.</returns>
		[[nodiscard]] auto operator<=>(const Ref& other) const noexcept { return std::compare_three_way{}(_ptr, other._ptr); }

		/// <summary>Constructs a new object and returns a reference to it.</summary>
		/// <typeparam name="Args">Constructor argument types.</typeparam>
		/// <param name="args">Arguments forwarded to the constructor of <c>T</c>.</param>
		/// <returns>Reference with a count of one.</returns>
		template<typename... Args>
		[[nodiscard]] static Ref Create(Args&&... args) { return Ref(new T(std::forward<Args>(args)...)); }

	private:
		/// <summary>Increments the count if not empty.</summary>
		/// <remarks>The type check is located here so that <c>T</c> may be incomplete where <c>Ref&lt;T&gt;</c> is only declared.</remarks>
		void Acquire() const noexcept
		{
			static_assert(std::derived_from<T, RefCounted>, "Class is not RefCounted, use Scope");

			if (_ptr)
				_ptr->IncRefCount();
		}
		/// <summary>Decrements the count and deletes the object if it reaches zero.</summary>
		void Release() noexcept
		{
			static_assert(std::derived_from<T, RefCounted>, "Class is not RefCounted, use Scope");

			if (_ptr && _ptr->DecRefCount())
				delete _ptr;
		}

		/// <summary>Referenced object.</summary>
		T* _ptr = nullptr;

		template<typename T2>
		friend class Ref;
	};

}

/// <summary>Hash specialization for <c>mstl::Ref</c>, based on the address.</summary>
template<typename T>
struct std::hash<mstl::Ref<T>>
{
	/// <summary>Computes the hash value.</summary>
	/// <param name="ref">Reference to hash.</param>
	/// <returns>Hash of the stored pointer.</returns>
	std::size_t operator()(const mstl::Ref<T>& ref) const noexcept { return std::hash<T*>{}(ref.Raw()); }
};
