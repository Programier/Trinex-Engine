export module Trinex.Core.Assert;

import Trinex.Core.BuildConfig;
import Trinex.Core.ETL;

namespace Trinex::Assert::detail
{
	template<typename T>
	constexpr decltype(auto) evaluate(T&& value)
	{
		if constexpr (!etl::is_pointer_v<etl::remove_cvref_t<T>> && etl::invocable<T>)
		{
			return etl::forward<T>(value)();
		}
		else
		{
			return etl::forward<T>(value);
		}
	}
} // namespace Trinex::Assert::detail

export namespace Trinex::Assert
{
	enum class FailureKind
	{
		Assertion,
		Verification,
		Failure,
		Unreachable,
		NotImplemented,
	};

	using AssertHandler = void (*)(FailureKind kind, StringView message, SourceLocation location);

	void assert_handler(AssertHandler handler) noexcept;

	[[noreturn]] void report_failure(FailureKind kind, StringView message, SourceLocation location);

	template<typename Expr, typename Message = StringView>
	inline void assertion(Expr&& expr, Message&& message = "Assertion failed",
	                      SourceLocation location = SourceLocation::current())
	{
		if constexpr (BuildConfig::assertions)
		{
			if (!static_cast<bool>(detail::evaluate(etl::forward<Expr>(expr)))) [[unlikely]]
				report_failure(FailureKind::Assertion, detail::evaluate(etl::forward<Message>(message)), location);
		}
	}

	template<typename Expr, typename Message = StringView>
	inline void verify(Expr&& expr, Message&& message = "Assertion failed", SourceLocation location = SourceLocation::current())
	{
		if (!static_cast<bool>(detail::evaluate(etl::forward<Expr>(expr)))) [[unlikely]]
			report_failure(FailureKind::Verification, detail::evaluate(etl::forward<Message>(message)), location);
	}

	template<typename Message = StringView>
	[[noreturn]] inline void failure(Message&& message = "Failure", SourceLocation location = SourceLocation::current())
	{
		report_failure(FailureKind::Failure, detail::evaluate(etl::forward<Message>(message)), location);
	}

	template<typename Message = StringView>
	[[noreturn]] inline void unreachable(Message&& message       = "Unreachable code reached",
	                                     SourceLocation location = SourceLocation::current())
	{
		report_failure(FailureKind::Unreachable, detail::evaluate(etl::forward<Message>(message)), location);
	}

	template<typename Message = StringView>
	[[noreturn]] inline void not_implemented(Message&& message       = "Not implemented",
	                                         SourceLocation location = SourceLocation::current())
	{
		report_failure(FailureKind::NotImplemented, detail::evaluate(etl::forward<Message>(message)), location);
	}
} // namespace Trinex::Assert
