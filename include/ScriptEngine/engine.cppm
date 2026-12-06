module;
#include <angelscript.h>
export module Trinex.ScriptEngine:Engine;

export namespace Trinex
{
	class trinex_api ScriptEngine final
	{
	private:
		asIScriptEngine* m_engine = nullptr;

	public:
		ScriptEngine();
		~ScriptEngine();

		ScriptEngine(const ScriptEngine&)            = delete;
		ScriptEngine(ScriptEngine&&)                 = delete;
		ScriptEngine& operator=(const ScriptEngine&) = delete;
		ScriptEngine& operator=(ScriptEngine&&)      = delete;

		static ScriptEngine* instance();

		[[nodiscard]] bool is_valid() const noexcept;
		[[nodiscard]] explicit operator bool() const noexcept;
		[[nodiscard]] asIScriptEngine* engine() const noexcept;
	};
} // namespace Trinex
