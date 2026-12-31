
// MFCApplication17Doc.cpp : implementation of the CMFCApplication17Doc class
//

#include "pch.h"
#include "framework.h"
// SHARED_HANDLERS can be defined in an ATL project implementing preview, thumbnail
// and search filter handlers and allows sharing of document code with that project.
#ifndef SHARED_HANDLERS
#include "MFCApplication17.h"
#endif

#include "MFCApplication17Doc.h"
#ifndef SHARED_HANDLERS
#include "MainFrm.h"
#endif

#include <propkey.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CMFCApplication17Doc

IMPLEMENT_DYNCREATE(CMFCApplication17Doc, CDocument)

BEGIN_MESSAGE_MAP(CMFCApplication17Doc, CDocument)
END_MESSAGE_MAP()


// CMFCApplication17Doc construction/destruction

CMFCApplication17Doc::CMFCApplication17Doc() noexcept
{
	// TODO: add one-time construction code here

}

CMFCApplication17Doc::~CMFCApplication17Doc()
{
	CMainFrame* pFrame = dynamic_cast<CMainFrame*>(AfxGetMainWnd());
	if (pFrame != nullptr)
		pFrame->m_wndRichEditPane.ClearDocument(this);
}

BOOL CMFCApplication17Doc::OnNewDocument()
{
	if (!CDocument::OnNewDocument())
		return FALSE;

	// Initialize per-document variables and expressions
	std::lock_guard<std::mutex> guard(g_mtx);
	m_script.clear();
	m_vMathExpression.clear();
	m_vVariable.clear();
	m_vVariable.reserve(100);
	CVariable var;
	var.set_name("a"); var.set_value(1);
	m_vVariable.push_back(var);
	var.set_name("b"); var.set_value(1);
	m_vVariable.push_back(var);

	m_vMathExpression.clear();
	m_vMathExpression.reserve(100);
	CMathExpression exp;
	std::string defaults[] = {"a*x+b"};
	for (auto &s : defaults)
	{
		if (s.length())
		{
			exp.set_expression(s);
			m_vMathExpression.push_back(exp);
			// register any variables from this document that the expression uses
			m_vMathExpression.back().register_variables(m_vVariable);
		}
	}

	return TRUE;
}




// CMFCApplication17Doc serialization

void CMFCApplication17Doc::Serialize(CArchive& ar)
{
	using nlohmann::json;
	const auto throwArchiveError = [](const TCHAR* message)
	{
		AfxMessageBox(message, MB_ICONERROR);
		AfxThrowArchiveException(CArchiveException::badSchema);
	};

	if (ar.IsStoring())
	{
#ifndef SHARED_HANDLERS
		CMainFrame* pFrame = dynamic_cast<CMainFrame*>(AfxGetMainWnd());
		CMDIChildWnd* pChild = pFrame == nullptr ? nullptr : pFrame->MDIGetActive();
		if (pChild != nullptr && pChild->GetActiveDocument() == this)
		{
			const std::string script = pFrame->m_wndRichEditPane.GetScriptText();
			std::lock_guard<std::mutex> guard(g_mtx);
			if (m_script != script)
			{
				m_script = script;
				SetModifiedFlag();
			}
		}
#endif
		std::lock_guard<std::mutex> guard(g_mtx);
		json document = {
			{"format", "MathFunctionCreator"},
			{"version", 1},
			{"script", m_script},
			{"expressions", json::array()},
			{"variables", json::array()}
		};

		for (auto& expression : m_vMathExpression)
		{
			float* section = expression.get_section();
			if (!std::isfinite(section[0]) || !std::isfinite(section[1]))
			{
				throwArchiveError(_T("Expression section bounds must be finite numbers."));
				return;
			}
			document["expressions"].push_back({
				{"expression", expression.get_expression()},
				{"implicit", expression.is_implicit()},
				{"section", {section[0], section[1]}},
				{"color", expression.get_color()}
			});
		}

		for (auto& variable : m_vVariable)
		{
			float* section = variable.get_section();
			if (!std::isfinite(variable.get_value()) || !std::isfinite(variable.get_step()) ||
				!std::isfinite(section[0]) || !std::isfinite(section[1]))
			{
				throwArchiveError(_T("Variable values, steps, and bounds must be finite numbers."));
				return;
			}
			document["variables"].push_back({
				{"name", variable.get_name()},
				{"value", variable.get_value()},
				{"step", variable.get_step()},
				{"section", {section[0], section[1]}},
				{"changing", variable.is_change()}
			});
		}

		std::string contents;
		try
		{
			contents = document.dump(2);
		}
		catch (const json::exception& error)
		{
			TRACE(_T("JSON document serialization failed: %S\n"), error.what());
			throwArchiveError(_T("The document could not be serialized as JSON."));
			return;
		}

		if (contents.size() > (std::numeric_limits<UINT>::max)())
		{
			throwArchiveError(_T("The document is too large to save."));
			return;
		}
		if (!contents.empty())
			ar.Write(contents.data(), static_cast<UINT>(contents.size()));
		return;
	}

	CFile* file = ar.GetFile();
	const ULONGLONG fileLength = file->GetLength();
	const ULONGLONG filePosition = file->GetPosition();
	const ULONGLONG contentLength = fileLength - filePosition;
	constexpr ULONGLONG maxDocumentSize = 64 * 1024 * 1024;
	if (filePosition > fileLength || contentLength > maxDocumentSize || contentLength > (std::numeric_limits<UINT>::max)())
	{
		throwArchiveError(_T("The selected document is too large or cannot be read."));
		return;
	}

	std::string contents(static_cast<size_t>(contentLength), '\0');
	if (!contents.empty())
	{
		const UINT bytesRead = ar.Read(&contents[0], static_cast<UINT>(contents.size()));
		if (bytesRead != contents.size())
		{
			throwArchiveError(_T("The selected document could not be read completely."));
			return;
		}
	}

	std::vector<CMathExpression> expressions;
	std::vector<CVariable> variables;
	std::string script;
	try
	{
		const json document = json::parse(contents);
		if (!document.is_object() || document.at("format") != "MathFunctionCreator" ||
			document.at("version") != 1 || !document.at("expressions").is_array() ||
			!document.at("variables").is_array())
		{
			throwArchiveError(_T("This is not a supported Math Function Creator document."));
			return;
		}
		if (document.contains("script"))
		{
			if (!document.at("script").is_string())
			{
				throwArchiveError(_T("The document script must be a string."));
				return;
			}
			script = document.at("script").get<std::string>();
		}

		for (const auto& item : document.at("variables"))
		{
			const auto& section = item.at("section");
			if (!section.is_array() || section.size() != 2 || !section[0].is_number() || !section[1].is_number())
			{
				throwArchiveError(_T("A variable in the document has invalid section bounds."));
				return;
			}

			CVariable variable;
			variable.set_name(item.at("name").get<std::string>());
			variable.set_value(item.at("value").get<float>());
			variable.set_step(item.at("step").get<float>());
			variable.set_section(section[0].get<float>(), section[1].get<float>());
			variable.set_change(item.at("changing").get<bool>());
			if (!std::isfinite(variable.get_value()) || !std::isfinite(variable.get_step()) ||
				!std::isfinite(section[0].get<float>()) || !std::isfinite(section[1].get<float>()))
			{
				throwArchiveError(_T("A variable in the document contains a non-finite number."));
				return;
			}
			variables.push_back(std::move(variable));
		}

		for (const auto& item : document.at("expressions"))
		{
			const auto& section = item.at("section");
			if (!section.is_array() || section.size() != 2 || !section[0].is_number() || !section[1].is_number())
			{
				throwArchiveError(_T("An expression in the document has invalid section bounds."));
				return;
			}

			CMathExpression expression;
			expression.set_expression(item.at("expression").get<std::string>());
			expression.set_implicit(item.at("implicit").get<bool>());
			expression.set_section(section[0].get<float>(), section[1].get<float>());
			expression.set_color(item.at("color").get<COLORREF>());
			if (!std::isfinite(section[0].get<float>()) || !std::isfinite(section[1].get<float>()))
			{
				throwArchiveError(_T("An expression in the document contains non-finite bounds."));
				return;
			}
			expressions.push_back(std::move(expression));
		}
	}
	catch (const json::exception& error)
	{
		TRACE(_T("JSON document parsing failed: %S\n"), error.what());
		throwArchiveError(_T("The selected file contains invalid or unsupported JSON document data."));
		return;
	}

	std::lock_guard<std::mutex> guard(g_mtx);
	m_script = std::move(script);
	m_vMathExpression.clear();
	m_vVariable = std::move(variables);
	m_vMathExpression = std::move(expressions);
	for (auto& expression : m_vMathExpression)
		expression.register_variables(m_vVariable);
}

#ifdef SHARED_HANDLERS

// Support for thumbnails
void CMFCApplication17Doc::OnDrawThumbnail(CDC& dc, LPRECT lprcBounds)
{
	// Modify this code to draw the document's data
	dc.FillSolidRect(lprcBounds, RGB(255, 255, 255));

	CString strText = _T("TODO: implement thumbnail drawing here");
	LOGFONT lf;

	CFont* pDefaultGUIFont = CFont::FromHandle((HFONT) GetStockObject(DEFAULT_GUI_FONT));
	pDefaultGUIFont->GetLogFont(&lf);
	lf.lfHeight = 36;

	CFont fontDraw;
	fontDraw.CreateFontIndirect(&lf);

	CFont* pOldFont = dc.SelectObject(&fontDraw);
	dc.DrawText(strText, lprcBounds, DT_CENTER | DT_WORDBREAK);
	dc.SelectObject(pOldFont);
}

// Support for Search Handlers
void CMFCApplication17Doc::InitializeSearchContent()
{
	CString strSearchContent;
	// Set search contents from document's data.
	// The content parts should be separated by ";"

	// For example:  strSearchContent = _T("point;rectangle;circle;ole object;");
	SetSearchContent(strSearchContent);
}

void CMFCApplication17Doc::SetSearchContent(const CString& value)
{
	if (value.IsEmpty())
	{
		RemoveChunk(PKEY_Search_Contents.fmtid, PKEY_Search_Contents.pid);
	}
	else
	{
		CMFCFilterChunkValueImpl *pChunk = nullptr;
		ATLTRY(pChunk = new CMFCFilterChunkValueImpl);
		if (pChunk != nullptr)
		{
			pChunk->SetTextValue(PKEY_Search_Contents, value, CHUNK_TEXT);
			SetChunkValue(pChunk);
		}
	}
}

#endif // SHARED_HANDLERS

// CMFCApplication17Doc diagnostics

#ifdef _DEBUG
void CMFCApplication17Doc::AssertValid() const
{
	CDocument::AssertValid();
}

void CMFCApplication17Doc::Dump(CDumpContext& dc) const
{
	CDocument::Dump(dc);
}
#endif //_DEBUG


// CMFCApplication17Doc commands
