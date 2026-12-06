module;
#include <angelscript.h>
module Trinex.ScriptEngine;

namespace Trinex
{
	static void message_callback(const asSMessageInfo* msg, void*)
	{
		(void) msg;
	}

	ScriptEngine::ScriptEngine() : m_engine(asCreateScriptEngine())
	{
		if (!m_engine)
			return;

		m_engine->SetMessageCallback(asFunctionPtr(&message_callback), nullptr, asCALL_CDECL);

		m_engine->SetEngineProperty(asEP_OPTIMIZE_BYTECODE, true);
		m_engine->SetEngineProperty(asEP_REQUIRE_ENUM_SCOPE, true);
		m_engine->SetEngineProperty(asEP_ALLOW_IMPLICIT_HANDLE_TYPES, true);
		m_engine->SetEngineProperty(asEP_DISALLOW_VALUE_ASSIGN_FOR_REF_TYPE, true);

		m_engine->SetEngineProperty(asEP_ALLOW_UNSAFE_REFERENCES, false);
		m_engine->SetEngineProperty(asEP_ALLOW_MULTILINE_STRINGS, true);

		m_engine->SetEngineProperty(asEP_INIT_GLOBAL_VARS_AFTER_BUILD, false);
	}

	ScriptEngine::~ScriptEngine()
	{
		if (m_engine)
			m_engine->ShutDownAndRelease();
	}

	ScriptEngine* ScriptEngine::instance()
	{
		static ScriptEngine engine;
		return &engine;
	}

	bool ScriptEngine::is_valid() const noexcept
	{
		return m_engine != nullptr;
	}

	ScriptEngine::operator bool() const noexcept
	{
		return is_valid();
	}

	asIScriptEngine* ScriptEngine::engine() const noexcept
	{
		return m_engine;
	}
} // namespace Trinex
