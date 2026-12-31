#pragma once

#include "types.hpp"

#include <cassert>
#include <concepts>
#include <cstddef>
#include <type_traits>
#include <utility>

namespace mstl
{

	/// <summary>Checks whether <c>Scope&lt;T&gt;</c> may own a <c>D</c>.</summary>
	/// <typeparam name="D">Source type.</typeparam>
	/// <typeparam name="T">Target type.</typeparam>
	/// <remarks>Different types require a virtual destructor in <c>T</c>.</remarks>
	template<typename D, typename T>
	concept ScopeConvertible = std::convertible_to<D*, T*> &&
		(std::same_as<std::remove_cv_t<D>, std::remove_cv_t<T>> || std::has_virtual_destructor_v<T>);

	template<typename T>
	class ScopeRef;

	/// <summary>Smart pointer with exclusive ownership.</summary>
	/// <typeparam name="T">Owned type. Arrays are not supported.</typeparam>
	/// <remarks>Movable, not copyable. Not thread-safe.</remarks>
	template<typename T>
	class Scope final
	{
	public:
		/// <summary>Creates an empty Scope.</summary>
		Scope(void) noexcept = default;
		/// <summary>Creates an empty Scope from <see langword="nullptr"/>.</summary>
		Scope(std::nullptr_t) noexcept {}
		/// <summary>Takes ownership of an object.</summary>
		/// <param name="instance">Object allocated with <c>new</c>, or <see langword="nullptr"/>.</param>
		explicit Scope(T* instance) noexcept : _ptr(instance) {}
		/// <summary>Deletes the owned object.</summary>
		~Scope(void) { Destroy(_ptr); }

		/// <summary>Copy construction is disabled.</summary>
		Scope(const Scope&) = delete;
		/// <summary>Copy assignment is disabled.</summary>
		Scope& operator=(const Scope&) = delete;

		/// <summary>Moves ownership.</summary>
		/// <param name="other">Source, empty afterwards.</param>
		Scope(Scope&& other) noexcept : _ptr(other.Transfer()) {}

		/// <summary>Moves ownership from a convertible type.</summary>
		/// <typeparam name="D">Source type.</typeparam>
		/// <param name="other">Source, empty afterwards.</param>
		template<typename D> requires ScopeConvertible<D, T>
		Scope(Scope<D>&& other) noexcept : _ptr(other.Transfer()) {}

		/// <summary>Deletes the owned object and takes over another.</summary>
		/// <param name="other">Source, empty afterwards.</param>
		/// <returns>Reference to this instance.</returns>
		/// <remarks>Safe for self-assignment.</remarks>
		Scope& operator=(Scope&& other) noexcept
		{
			Reset(other.Transfer());

			return *this;
		}

		/// <summary>Deletes the owned object.</summary>
		/// <returns>Reference to this instance.</returns>
		Scope& operator=(std::nullptr_t) noexcept
		{
			Reset();

			return *this;
		}

		/// <summary>Returns a non-owning reference of another type.</summary>
		/// <typeparam name="T2">Target type.</typeparam>
		/// <returns>Reference to the owned object.</returns>
		/// <remarks>Checked by <c>assert</c> in debug builds for polymorphic types.</remarks>
		template<typename T2>
		[[nodiscard]] ScopeRef<T2> As(void) const & noexcept { return ScopeRef<T>(*this).template As<T2>(); }
		/// <summary>Disabled for temporaries to prevent dangling references.</summary>
		/// <typeparam name="T2">Target type.</typeparam>
		template<typename T2>
		ScopeRef<T2> As(void) const && = delete;

		/// <summary>Checks whether an object is owned.</summary>
		/// <returns><see langword="true"/> if not empty.</returns>
		[[nodiscard]] explicit operator bool(void) const noexcept { return _ptr != nullptr; }

		/// <summary>Accesses members of the object.</summary>
		/// <returns>Pointer to the object.</returns>
		/// <remarks>Must not be empty.</remarks>
		T* operator->(void) const noexcept { assert(_ptr); return _ptr; }
		/// <summary>Dereferences the object.</summary>
		/// <returns>Reference to the object.</returns>
		/// <remarks>Must not be empty.</remarks>
		T& operator*(void) const noexcept { assert(_ptr); return *_ptr; }
		/// <summary>Returns the raw pointer without transferring ownership.</summary>
		/// <returns>Stored pointer or <see langword="nullptr"/>.</returns>
		[[nodiscard]] T* Raw(void) const noexcept { return _ptr; }

		/// <summary>Takes a new object and deletes the old one.</summary>
		/// <param name="instance">New object or <see langword="nullptr"/>.</param>
		void Reset(T* instance = nullptr) noexcept
		{
			T* old = std::exchange(_ptr, instance);

			if (old != instance)
				Destroy(old);
		}

		/// <summary>Exchanges the objects of two Scopes.</summary>
		/// <param name="other">Scope to swap with.</param>
		void Swap(Scope& other) noexcept { std::swap(_ptr, other._ptr); }

		/// <summary>
		/// Transfers ownership out of this Scope.
		/// </summary>
		/// <returns>Raw pointer. The caller has to delete it.</returns>
		[[nodiscard]] T* Transfer(void) noexcept { return std::exchange(_ptr, nullptr); }

		/// <summary>Compares addresses.</summary>
		/// <typeparam name="D">Type of the other Scope.</typeparam>
		/// <param name="other">Right operand.</param>
		/// <returns><see langword="true"/> if both addresses match.</returns>
		template<typename D>
		[[nodiscard]] bool operator==(const Scope<D>& other) const noexcept { return _ptr == other.Raw(); }
		/// <summary>Checks for an empty Scope.</summary>
		/// <returns><see langword="true"/> if empty.</returns>
		[[nodiscard]] bool operator==(std::nullptr_t) const noexcept { return _ptr == nullptr; }

		/// <summary>Constructs a new owned object.</summary>
		/// <typeparam name="Args">Constructor argument types.</typeparam>
		/// <param name="args">Arguments forwarded to the constructor of <c>T</c>.</param>
		/// <returns>Scope owning the object.</returns>
		template<typename... Args>
		[[nodiscard]] static Scope Create(Args&&... args) { return Scope(new T(std::forward<Args>(args)...)); }

	private:
		/// <summary>Deletes an object of a complete type.</summary>
		/// <param name="instance">Object or <see langword="nullptr"/>.</param>
		static void Destroy(T* instance) noexcept
		{
			static_assert(sizeof(T) > 0, "Cannot delete an incomplete type");
			delete instance;
		}

		/// <summary>Owned object.</summary>
		T* _ptr = nullptr;
	};

	/// <summary>Non-owning reference to an object.</summary>
	/// <typeparam name="T">Referenced type.</typeparam>
	/// <remarks>Does not detect destruction of the object.</remarks>
	template<typename T>
	class ScopeRef final
	{
	public:
		/// <summary>Creates an empty reference.</summary>
		ScopeRef(void) noexcept = default;
		/// <summary>Creates an empty reference from <see langword="nullptr"/>.</summary>
		ScopeRef(std::nullptr_t) noexcept {}
		/// <summary>References an object.</summary>
		/// <param name="instance">Object or <see langword="nullptr"/>.</param>
		ScopeRef(T* instance) noexcept : _obj(instance) {}

		/// <summary>Converts from another reference.</summary>
		/// <typeparam name="D">Source type.</typeparam>
		/// <param name="other">Source.</param>
		template<typename D> requires std::convertible_to<D*, T*>
		ScopeRef(const ScopeRef<D>& other) noexcept : _obj(other.Raw()) {}

		/// <summary>References the object of a Scope.</summary>
		/// <typeparam name="D">Source type.</typeparam>
		/// <param name="other">Source.</param>
		template<typename D> requires std::convertible_to<D*, T*>
		ScopeRef(const Scope<D>& other) noexcept : _obj(other.Raw()) {}

		/// <summary>Disabled for temporaries to prevent dangling references.</summary>
		/// <typeparam name="D">Source type.</typeparam>
		/// <param name="other">Temporary Scope.</param>
		template<typename D> requires std::convertible_to<D*, T*>
		ScopeRef(const Scope<D>&&) = delete;

		/// <summary>Casts statically to another type.</summary>
		/// <typeparam name="T2">Target type.</typeparam>
		/// <returns>Reference of type <c>T2</c>.</returns>
		/// <remarks>Checked by <c>assert</c> in debug builds for polymorphic types.</remarks>
		template<typename T2>
		[[nodiscard]] ScopeRef<T2> As(void) const noexcept
		{
			if constexpr (std::is_polymorphic_v<T>)
				assert(!_obj || dynamic_cast<T2*>(_obj));

			return ScopeRef<T2>(static_cast<T2*>(_obj));
		}

		/// <summary>Checks whether the pointer is set.</summary>
		/// <returns><see langword="true"/> if not empty.</returns>
		[[nodiscard]] explicit operator bool(void) const noexcept { return _obj != nullptr; }

		/// <summary>Accesses members of the object.</summary>
		/// <returns>Pointer to the object.</returns>
		/// <remarks>Must not be empty.</remarks>
		T* operator->(void) const noexcept { assert(_obj); return _obj; }
		/// <summary>Dereferences the object.</summary>
		/// <returns>Reference to the object.</returns>
		/// <remarks>Must not be empty.</remarks>
		T& operator*(void) const noexcept { assert(_obj); return *_obj; }
		/// <summary>Returns the raw pointer.</summary>
		/// <returns>Stored pointer or <see langword="nullptr"/>.</returns>
		[[nodiscard]] T* Raw(void) const noexcept { return _obj; }

		/// <summary>Compares addresses.</summary>
		/// <typeparam name="D">Type of the other reference.</typeparam>
		/// <param name="other">Right operand.</param>
		/// <returns><see langword="true"/> if both addresses match.</returns>
		template<typename D>
		[[nodiscard]] bool operator==(const ScopeRef<D>& other) const noexcept { return _obj == other.Raw(); }
		/// <summary>Compares with the address owned by a Scope.</summary>
		/// <typeparam name="D">Type of the Scope.</typeparam>
		/// <param name="other">Right operand.</param>
		/// <returns><see langword="true"/> if both addresses match.</returns>
		template<typename D>
		[[nodiscard]] bool operator==(const Scope<D>& other) const noexcept { return _obj == other.Raw(); }
		/// <summary>Checks for an empty reference.</summary>
		/// <returns><see langword="true"/> if empty.</returns>
		[[nodiscard]] bool operator==(std::nullptr_t) const noexcept { return _obj == nullptr; }

	private:
		/// <summary>Referenced object.</summary>
		T* _obj = nullptr;

	};

}
