#include <astfri-text/impl/BaseObjects.hpp>

#include <fstream>

using namespace astfri::text;

#pragma region TextBuilder
TextBuilder::TextBuilder(Config const& config) :
    m_config(config)
{
}

std::string& TextBuilder::get_text()
{
    return m_text;
}

void TextBuilder::reset()
{
    m_text.clear();
    m_rowCounter  = 1;
    m_indentation = 0;
    m_isEmptyLine = true;
}

void TextBuilder::write_space(int count)
{
    m_text.append(count, ' ');
}

void TextBuilder::write_new_line(int count)
{
    m_text.append(count, '\n');
    m_rowCounter += count;
    m_isEmptyLine = true;
}

void TextBuilder::write(std::string_view text)
{
    if (m_isEmptyLine)
    {
        m_text.append(m_indentation * 4, ' ');
        m_isEmptyLine = false;
    }
    m_text.append(text);
}

void TextBuilder::write_comma_space()
{
    m_text.append(", ");
}

void TextBuilder::write_block_opening(NewOrCurrentLine isNew, IncreaseIndentation inc)
{
    if (isNew)
    {
        m_text.push_back('\n');
        ++m_rowCounter;
        m_isEmptyLine = true;
    }
    else
    {
        m_text.push_back(' ');
    }
    if (m_isEmptyLine)
    {
        m_text.append(m_indentation * 4, ' ');
        m_isEmptyLine = false;
    }
    m_text.push_back('{');
    m_text.push_back('\n');
    ++m_rowCounter;
    m_isEmptyLine = true;
    if (inc)
    {
        ++m_indentation;
    }
}

void TextBuilder::write_block_closing(DecreaseIndentation dec)
{
    if (dec)
    {
        --m_indentation;
    }
    if (m_isEmptyLine)
    {
        m_text.append(m_indentation * 4, ' ');
        m_isEmptyLine = false;
    }
    m_text.push_back('}');
}

void TextBuilder::increase_indentation()
{
    ++m_indentation;
}

void TextBuilder::decrease_indentation()
{
    --m_indentation;
}
#pragma endregion

// --------

#pragma region Exporter
Exporter::Exporter(Config const& config) :
    m_config(config)
{
    std::filesystem::path cp = std::filesystem::current_path();
    bool foundBuildFolder = false;
    while (true)
    {
        std::filesystem::path buildPath = cp / "build";
        std::error_code ec;
        if (std::filesystem::is_directory(buildPath, ec) && !ec)
        {
            foundBuildFolder = true;
            m_defaultPath = buildPath;
            m_defaultPath /= "text_output";
            break;
        }
        if (cp == cp.root_path())
        {
            break;
        }
        cp = cp.parent_path();
    }
    if (!foundBuildFolder)
    {
        m_defaultPath = "text_output";
    }
}

void Exporter::export_file(std::string_view text, std::ostream* ost) const
{
    if (ost)
    {
        *ost << text;
        return;
    }
    std::filesystem::path directory;
    if (m_config.filePath == "default")
    {
        directory = m_defaultPath;
    }
    else if (m_config.filePath.empty())
    {
        directory = std::filesystem::current_path() / "text_output";
    }
    else
    {
        directory = m_config.filePath;
        directory /= "text_output";
    }
    std::filesystem::create_directories(directory);
    std::filesystem::path fullPath = directory;
    fullPath /= create_file_name();
    std::ofstream file(fullPath);
    if (!file)
    {
        throw std::runtime_error("Cannot create file: " + fullPath.string());
    }
    file << text;
    file.close();
}

std::string Exporter::create_file_name() const
{
    if (m_config.fileFormat == "c++")
    {
        return m_config.fileName + ".hpp";
    }
    else if (m_config.fileFormat == "java")
    {
        return m_config.fileName + ".java";
    }
    else if (m_config.fileFormat == "html")
    {
        return m_config.fileName + ".html";
    }
    else
    {
        return m_config.fileName + ".txt";
    }
}
#pragma endregion