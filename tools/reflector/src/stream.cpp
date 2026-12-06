#include <cassert>
#include <model.hpp>
#include <stream.hpp>

namespace Reflector
{
	CodeWriter::Indentation::Indentation(CodeWriter& writer) : m_writer(writer), m_previous_level(writer.m_indent_level)
	{
		m_writer.indent();
	}

	CodeWriter::Indentation::~Indentation()
	{
		while (m_writer.m_indent_level > m_previous_level)
			m_writer.unindent();
	}

	CodeWriter::CodeWriter(std::string_view indent) : m_indent(indent) {}

	CodeWriter& CodeWriter::reserve(std::size_t size)
	{
		const std::size_t current_size = m_text.size();

		if (m_text.capacity() - current_size >= size)
			return *this;

		m_text.reserve(current_size + size);
		return *this;
	}

	CodeWriter& CodeWriter::write(std::string_view text)
	{
		std::size_t offset = 0;

		while (offset < text.size())
		{
			const std::size_t line_end = text.find_first_of("\r\n", offset);

			if (m_line_start && offset != line_end)
			{
				m_text.append(m_current_indent);
				m_line_start = false;
			}

			if (line_end == std::string_view::npos)
			{
				m_text.append(text.substr(offset));
				return *this;
			}

			m_text.append(text.substr(offset, line_end - offset));
			m_text += '\n';
			m_line_start = true;

			offset = line_end + 1;
			if (text[line_end] == '\r' && offset < text.size() && text[offset] == '\n')
				++offset;
		}

		return *this;
	}

	CodeWriter& CodeWriter::line(std::string_view text)
	{
		return write(text).write("\n");
	}

	CodeWriter& CodeWriter::write(const Object* object)
	{
		if (object == nullptr || object->is_a(ObjectKind::Module))
			return *this;

		write(object->owner);
		write("::");
		write(object->name);
		return *this;
	}

	CodeWriter& CodeWriter::line(const Object* object)
	{
		return write(object).write("\n");
	}

	CodeWriter& CodeWriter::indent()
	{
		++m_indent_level;
		m_current_indent += m_indent;
		return *this;
	}

	CodeWriter& CodeWriter::unindent()
	{
		assert(m_indent_level > 0);
		--m_indent_level;
		m_current_indent.resize(m_current_indent.size() - m_indent.size());
		return *this;
	}

	CodeWriter::Indentation CodeWriter::scope()
	{
		return Indentation(*this);
	}

	std::string_view CodeWriter::text() const noexcept
	{
		return m_text;
	}
} // namespace Reflector
