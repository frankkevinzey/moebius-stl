#pragma once

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>

// ---- Integer types ------------------------------------------------------
/// <summary>Signed 8-bit integer.</summary>
using s8  = std::int8_t;
/// <summary>Signed 16-bit integer.</summary>
using s16 = std::int16_t;
/// <summary>Signed 32-bit integer.</summary>
using s32 = std::int32_t;
/// <summary>Signed 64-bit integer.</summary>
using s64 = std::int64_t;

/// <summary>Unsigned 8-bit integer.</summary>
using u8  = std::uint8_t;
/// <summary>Unsigned 16-bit integer.</summary>
using u16 = std::uint16_t;
/// <summary>Unsigned 32-bit integer.</summary>
using u32 = std::uint32_t;
/// <summary>Unsigned 64-bit integer.</summary>
using u64 = std::uint64_t;

/// <summary>Unsigned integer for sizes and indices.</summary>
using usize = std::size_t;

// ---- Floating point types -----------------------------------------------
/// <summary>32-bit IEC 559 floating point.</summary>
using f32 = float;
/// <summary>64-bit IEC 559 floating point.</summary>
using f64 = double;
/// <summary>Extended precision floating point.</summary>
/// <remarks>Size and precision depend on the platform.</remarks>
using extended = long double; // platform dependent: 64, 80 or 128 bit

static_assert(std::numeric_limits<f32>::is_iec559 && sizeof(f32) == 4);
static_assert(std::numeric_limits<f64>::is_iec559 && sizeof(f64) == 8);

namespace mstl
{

	// ---- Limits -------------------------------------------------------------
	// Parentheses around min/max block the macros from <windows.h>.
	/// <summary>Smallest value of <c>s8</c>.</summary>
	inline constexpr s8  S8_MIN  = (std::numeric_limits<s8>::min)();
	/// <summary>Smallest value of <c>s16</c>.</summary>
	inline constexpr s16 S16_MIN = (std::numeric_limits<s16>::min)();
	/// <summary>Smallest value of <c>s32</c>.</summary>
	inline constexpr s32 S32_MIN = (std::numeric_limits<s32>::min)();
	/// <summary>Smallest value of <c>s64</c>.</summary>
	inline constexpr s64 S64_MIN = (std::numeric_limits<s64>::min)();

	/// <summary>Largest value of <c>s8</c>.</summary>
	inline constexpr s8  S8_MAX  = (std::numeric_limits<s8>::max)();
	/// <summary>Largest value of <c>s16</c>.</summary>
	inline constexpr s16 S16_MAX = (std::numeric_limits<s16>::max)();
	/// <summary>Largest value of <c>s32</c>.</summary>
	inline constexpr s32 S32_MAX = (std::numeric_limits<s32>::max)();
	/// <summary>Largest value of <c>s64</c>.</summary>
	inline constexpr s64 S64_MAX = (std::numeric_limits<s64>::max)();

	/// <summary>Largest value of <c>u8</c>.</summary>
	inline constexpr u8  U8_MAX  = (std::numeric_limits<u8>::max)();
	/// <summary>Largest value of <c>u16</c>.</summary>
	inline constexpr u16 U16_MAX = (std::numeric_limits<u16>::max)();
	/// <summary>Largest value of <c>u32</c>.</summary>
	inline constexpr u32 U32_MAX = (std::numeric_limits<u32>::max)();
	/// <summary>Largest value of <c>u64</c>.</summary>
	inline constexpr u64 U64_MAX = (std::numeric_limits<u64>::max)();

	// ---- Bit helpers --------------------------------------------------------
	/// <summary>Creates a 32-bit mask with one bit set.</summary>
	/// <param name="shift">Bit index from 0 to 31.</param>
	/// <returns>The bit mask.</returns>
	[[nodiscard]] constexpr u32 Bit(const u32 shift) noexcept
	{
		assert(shift < 32);

		return u32{1} << shift;
	}

	/// <summary>Creates a 64-bit mask with one bit set.</summary>
	/// <param name="shift">Bit index from 0 to 63.</param>
	/// <returns>The bit mask.</returns>
	[[nodiscard]] constexpr u64 Bit64(const u32 shift) noexcept
	{
		assert(shift < 64);

		return u64{1} << shift;
	}

	// ---- Basic structs ------------------------------------------------------
	/// <summary>Two-dimensional size.</summary>
	struct Extent2D final
	{
		/// <summary>Width.</summary>
		u32 Width  = 0;
		/// <summary>Height.</summary>
		u32 Height = 0;

		/// <summary>Compares all members.</summary>
		/// <returns><see langword="true"/> if equal.</returns>
		bool operator==(const Extent2D&) const = default;
	};

	/// <summary>Three-dimensional size.</summary>
	struct Extent3D final
	{
		/// <summary>Width.</summary>
		u32 Width  = 0;
		/// <summary>Height.</summary>
		u32 Height = 0;
		/// <summary>Depth.</summary>
		u32 Depth  = 0;

		/// <summary>Compares all members.</summary>
		/// <returns><see langword="true"/> if equal.</returns>
		bool operator==(const Extent3D&) const = default;
	};

	/// <summary>Viewport rectangle with depth range.</summary>
	struct Viewport final
	{
		/// <summary>X position of the origin.</summary>
		f32 X        = 0.0f;
		/// <summary>Y position of the origin.</summary>
		f32 Y        = 0.0f;
		/// <summary>Width.</summary>
		f32 Width    = 0.0f;
		/// <summary>Height.</summary>
		f32 Height   = 0.0f;
		/// <summary>Minimum depth.</summary>
		f32 MinDepth = 0.0f;
		/// <summary>Maximum depth.</summary>
		f32 MaxDepth = 1.0f;

		/// <summary>Compares all members.</summary>
		/// <returns><see langword="true"/> if equal.</returns>
		bool operator==(const Viewport&) const = default;
	};

	/// <summary>Scissor rectangle.</summary>
	struct Scissor final
	{
		/// <summary>X offset.</summary>
		s32 X      = 0;
		/// <summary>Y offset.</summary>
		s32 Y      = 0;
		/// <summary>Width.</summary>
		u32 Width  = 0;
		/// <summary>Height.</summary>
		u32 Height = 0;

		/// <summary>Compares all members.</summary>
		/// <returns><see langword="true"/> if equal.</returns>
		bool operator==(const Scissor&) const = default;
	};

}
