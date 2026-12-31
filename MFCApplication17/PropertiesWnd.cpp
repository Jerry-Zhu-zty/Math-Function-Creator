
#include "pch.h"
#include "framework.h"

#include "PropertiesWnd.h"
#include "Resource.h"
#include "MainFrm.h"
#include "MFCApplication17.h"
#include "MFCApplication17Doc.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

/////////////////////////////////////////////////////////////////////////////
// CResourceViewBar

CPropertiesWnd::CPropertiesWnd() noexcept
{
	m_nComboHeight = 0;
}

CPropertiesWnd::~CPropertiesWnd()
{
	if (GetSafeHwnd() != nullptr)
	{
		::KillTimer(this->GetSafeHwnd(), 1);
	}
}

void CPropertiesWnd::ResetSelection()
{
	m_pCurrentItem = nullptr;
	m_currentStr.Empty();
	if (m_wndPropList.GetSafeHwnd() != nullptr)
	{
		m_wndPropList.RemoveAll();
		InitPropList();
	}
}

BEGIN_MESSAGE_MAP(CPropertiesWnd, CDockablePane)
	ON_WM_CREATE()
	ON_WM_SIZE()
	ON_COMMAND(ID_EXPAND_ALL, OnExpandAllProperties)
	ON_UPDATE_COMMAND_UI(ID_EXPAND_ALL, OnUpdateExpandAllProperties)
	ON_COMMAND(ID_SORTPROPERTIES, OnSortProperties)
	ON_UPDATE_COMMAND_UI(ID_SORTPROPERTIES, OnUpdateSortProperties)
	ON_COMMAND(ID_PROPERTIES1, OnProperties1)
	ON_UPDATE_COMMAND_UI(ID_PROPERTIES1, OnUpdateProperties1)
	ON_COMMAND(ID_PROPERTIES2, OnProperties2)
	ON_UPDATE_COMMAND_UI(ID_PROPERTIES2, OnUpdateProperties2)
	ON_WM_SETFOCUS()
	ON_WM_SETTINGCHANGE()
	ON_REGISTERED_MESSAGE(AFX_WM_PROPERTY_CHANGED, OnPropertyChanged)
	ON_MESSAGE(WM_USER_SELECT, &CPropertiesWnd::OnUserSelect)
	ON_WM_TIMER()
	ON_MESSAGE(WM_USER_NOTIFY, &CPropertiesWnd::OnUserNotify)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CResourceViewBar message handlers

void CPropertiesWnd::AdjustLayout()
{
	if (GetSafeHwnd () == nullptr || (AfxGetMainWnd() != nullptr && AfxGetMainWnd()->IsIconic()))
	{
		return;
	}

	CRect rectClient;
	GetClientRect(rectClient);

	int cyTlb = m_wndToolBar.CalcFixedLayout(FALSE, TRUE).cy;

	//m_wndObjectCombo.SetWindowPos(nullptr, rectClient.left, rectClient.top, rectClient.Width(), m_nComboHeight, SWP_NOACTIVATE | SWP_NOZORDER);
	m_wndToolBar.SetWindowPos(nullptr, rectClient.left, rectClient.top /*+ m_nComboHeight*/, rectClient.Width(), cyTlb, SWP_NOACTIVATE | SWP_NOZORDER);
	m_wndPropList.SetWindowPos(nullptr, rectClient.left, rectClient.top /*+ m_nComboHeight*/ + cyTlb, rectClient.Width(), rectClient.Height() -(/*m_nComboHeight+*/cyTlb), SWP_NOACTIVATE | SWP_NOZORDER);
}

int CPropertiesWnd::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CDockablePane::OnCreate(lpCreateStruct) == -1)
		return -1;

	CRect rectDummy;
	rectDummy.SetRectEmpty();

	// Create combo:
	const DWORD dwViewStyle = WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_BORDER | CBS_SORT | WS_CLIPSIBLINGS | WS_CLIPCHILDREN;

	//if (!m_wndObjectCombo.Create(dwViewStyle, rectDummy, this, 1))
	//{
	//	TRACE0("Failed to create Properties Combo \n");
	//	return -1;      // fail to create
	//}

	//m_wndObjectCombo.AddString(_T("Application"));
	//m_wndObjectCombo.AddString(_T("Properties Window"));
	//m_wndObjectCombo.SetCurSel(0);

	//CRect rectCombo;
	//m_wndObjectCombo.GetClientRect (&rectCombo);

	//m_nComboHeight = rectCombo.Height();

	if (!m_wndPropList.Create(WS_VISIBLE | WS_CHILD, rectDummy, this, 2))
	{
		TRACE0("Failed to create Properties Grid \n");
		return -1;      // fail to create
	}

	InitPropList();

	m_wndToolBar.Create(this, AFX_DEFAULT_TOOLBAR_STYLE, IDR_PROPERTIES);
	m_wndToolBar.LoadToolBar(IDR_PROPERTIES, 0, 0, TRUE /* Is locked */);
	m_wndToolBar.CleanUpLockedImages();
	m_wndToolBar.LoadBitmap(theApp.m_bHiColorIcons ? IDB_PROPERTIES_HC : IDR_PROPERTIES, 0, 0, TRUE /* Locked */);

	m_wndToolBar.SetPaneStyle(m_wndToolBar.GetPaneStyle() | CBRS_TOOLTIPS | CBRS_FLYBY);
	m_wndToolBar.SetPaneStyle(m_wndToolBar.GetPaneStyle() & ~(CBRS_GRIPPER | CBRS_SIZE_DYNAMIC | CBRS_BORDER_TOP | CBRS_BORDER_BOTTOM | CBRS_BORDER_LEFT | CBRS_BORDER_RIGHT));
	m_wndToolBar.SetOwner(this);

	// All commands will be routed via this control , not via the parent frame:
	m_wndToolBar.SetRouteCommandsViaFrame(FALSE);

	AdjustLayout();
	//::SetTimer(this->GetSafeHwnd(), 1, 50, NULL);
	return 0;
}

void CPropertiesWnd::OnSize(UINT nType, int cx, int cy)
{
	CDockablePane::OnSize(nType, cx, cy);
	AdjustLayout();
}

void CPropertiesWnd::OnExpandAllProperties()
{
	m_wndPropList.ExpandAll();
}

void CPropertiesWnd::OnUpdateExpandAllProperties(CCmdUI* /* pCmdUI */)
{
}

void CPropertiesWnd::OnSortProperties()
{
	m_wndPropList.SetAlphabeticMode(!m_wndPropList.IsAlphabeticMode());
}

void CPropertiesWnd::OnUpdateSortProperties(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_wndPropList.IsAlphabeticMode());
}

void CPropertiesWnd::OnProperties1()
{
	std::lock_guard<std::mutex> guard(g_mtx);
	CString value = m_wndPropList.GetProperty(0)->GetSubItem(0)->GetValue();
	int index = 0;
	{
	CMFCApplication17Doc* pDoc = nullptr;
	if (AfxGetMainWnd() && AfxGetMainWnd()->IsKindOf(RUNTIME_CLASS(CMDIFrameWndEx)))
	{
		CMDIChildWnd* pChild = ((CMDIFrameWndEx*)AfxGetMainWnd())->MDIGetActive();
		if (pChild) pDoc = (CMFCApplication17Doc*)pChild->GetActiveDocument();
	}
	if (!pDoc) return;

	if (m_nCurrentType == 0)
	{
		for (auto& a : pDoc->GetMathExpressions())
		{
			if (CA2W(a.get_expression().c_str()) == value)
			{
				pDoc->GetMathExpressions().erase(pDoc->GetMathExpressions().begin() + index);
				pDoc->SetModifiedFlag();
				::PostMessage(m_classViewWnd, WM_USER_NOTIFY, NULL, NULL);
				break;
			}
			index++;

		}
	}
	else if (m_nCurrentType == 1)
	{
		for (auto& a : pDoc->GetVariables())
		{
			if (CA2W(a.get_name().c_str()) == value)
			{
				pDoc->GetVariables().erase(pDoc->GetVariables().begin() + index);
				pDoc->SetModifiedFlag();
				for (auto &aa : pDoc->GetMathExpressions())
				{
					aa.refresh();
				}
				::PostMessage(m_classViewWnd, WM_USER_NOTIFY, NULL, NULL);
				break;
			}
			index++;
		}
	}
}
	// TODO: Add your command handler code here
}

void CPropertiesWnd::OnUpdateProperties1(CCmdUI* /*pCmdUI*/)
{

	// TODO: Add your command update UI handler code here
}

void CPropertiesWnd::OnProperties2()
{
	std::lock_guard<std::mutex> guard(g_mtx);
	CString value = m_wndPropList.GetProperty(0)->GetSubItem(0)->GetValue();
	wstring wstr = value.GetString();
	string str(wstr.begin(), wstr.end());
	CMathExpression math;
	math.set_expression(str);
	if (isnan(math.result(0))) {
		AfxMessageBox(L"type error");
	}
	else {
		AfxMessageBox(L"ok");
	}
	// TODO: Add your command handler code here
}

void CPropertiesWnd::OnUpdateProperties2(CCmdUI* /*pCmdUI*/)
{
	// TODO: Add your command update UI handler code here
}

void CPropertiesWnd::InitPropList()
{
	SetPropListFont();

	m_wndPropList.EnableHeaderCtrl(FALSE);
	m_wndPropList.EnableDescriptionArea();
	m_wndPropList.SetVSDotNetLook();
	m_wndPropList.MarkModifiedProperties();

	CMFCPropertyGridProperty* pGroup1 = new CMFCPropertyGridProperty(_T("Appearance"));

	CMFCPropertyGridProperty* pProp = NULL;//new CMFCPropertyGridProperty(_T("Action"), _T("Run"), _T("One of: None, Thin, Resizable, or Dialog Frame"));
	if (m_pCurrentItem != NULL)
	{
		if (m_nCurrentType == 0)
		{
			pGroup1->AddSubItem(new CMFCPropertyGridProperty(_T("Caption"), (_variant_t)/*_T("About")*/m_currentStr, _T("Expression to plot as a function.")));

			pProp = new CMFCPropertyGridProperty(_T("Type"), ((CMathExpression*)m_pCurrentItem)->is_implicit() ? _T("Implicit") : _T("Normal"), _T("Normal plots y=f(x); Implicit plots F(x,y)=0 and requires both x and y."));
			pProp->AddOption(_T("Normal"));
			pProp->AddOption(_T("Implicit"));
			pProp->AllowEdit(FALSE);
			pGroup1->AddSubItem(pProp);

			//pGroup1->AddSubItem(new CMFCPropertyGridColorProperty(_T("Color"), RGB(0, 0, 0), NULL, _T("Color of function")));
			CMFCPropertyGridColorProperty* pColorProp = new CMFCPropertyGridColorProperty(_T("Color"), (_variant_t)((CMathExpression*)m_pCurrentItem)->get_color(), NULL, _T("Color used to draw the function."));
			pColorProp->EnableOtherButton(_T("Other..."));
			pColorProp->EnableAutomaticButton(_T("Default"), RGB(0, 0, 0));
			pGroup1->AddSubItem(pColorProp);
		}

		if (m_nCurrentType == 1)
		{
			pGroup1->AddSubItem(new CMFCPropertyGridProperty(_T("Caption"), (_variant_t)/*_T("About")*/m_currentStr, _T("Name used to reference this variable in expressions.")));

			pGroup1->AddSubItem(new CMFCPropertyGridProperty(_T("Value"), (_variant_t)((CVariable*)m_pCurrentItem)->get_value(), _T("Current value substituted into expressions that use this variable.")));
			pGroup1->AddSubItem(new CMFCPropertyGridProperty(_T("Step"), (_variant_t)((CVariable*)m_pCurrentItem)->get_step(), _T("Amount the value changes on each animation tick; its direction reverses at the limits.")));
			pProp = new CMFCPropertyGridProperty(_T("Action"), ((CVariable*)m_pCurrentItem)->is_change() ? _T("Run") : _T("Pause"), _T("Run or pause automatic changes to this variable's value."));
			pProp->AddOption(_T("Run"));
			pProp->AddOption(_T("Pause"));
			//pProp->AddOption(_T("Resizable"));
			//pProp->AddOption(_T("Dialog Frame"));
			pProp->AllowEdit(FALSE);

			pGroup1->AddSubItem(pProp);
		}

	}
		//pGroup1->AddSubItem(new CMFCPropertyGridProperty(_T("Caption"), (_variant_t)_T("About"), _T("Specifies the text that will be displayed in the window's title bar")));

		m_wndPropList.AddProperty(pGroup1);

	if (m_pCurrentItem != NULL && (m_nCurrentType == 0 || m_nCurrentType == 1))
	{
		CMFCPropertyGridProperty* pSec = new CMFCPropertyGridProperty(_T("Section"), 0, TRUE);
		if (m_nCurrentType == 0)
		{
			pProp = new CMFCPropertyGridProperty(_T("Left"), (_variant_t)((CMathExpression*)m_pCurrentItem)->get_section()[0], _T("Lower x-bound for a Normal function; equal bounds disable the range restriction."));
			//pProp->EnableSpinControl(TRUE);
			pSec->AddSubItem(pProp);

			pProp = new CMFCPropertyGridProperty(_T("Right"), (_variant_t)((CMathExpression*)m_pCurrentItem)->get_section()[1], _T("Upper x-bound for a Normal function; equal bounds disable the range restriction."));
			//pProp->EnableSpinControl(TRUE);
			pSec->AddSubItem(pProp);
		}
		else
		{
			pProp = new CMFCPropertyGridProperty(_T("Min"), (_variant_t)((CVariable*)m_pCurrentItem)->get_section()[0], _T("Minimum value reached by the variable animation."));
			//pProp->EnableSpinControl(TRUE);
			pSec->AddSubItem(pProp);

			pProp = new CMFCPropertyGridProperty(_T("Max"), (_variant_t)((CVariable*)m_pCurrentItem)->get_section()[1], _T("Maximum value reached by the variable animation."));
			//pProp->EnableSpinControl(TRUE);
			pSec->AddSubItem(pProp);
		}
		m_wndPropList.AddProperty(pSec);
		pSec->Expand();
	}

	/*CMFCPropertyGridProperty* pGroup2 = new CMFCPropertyGridProperty(_T("Font"));

	LOGFONT lf;
	CFont* font = CFont::FromHandle((HFONT)GetStockObject(DEFAULT_GUI_FONT));
	font->GetLogFont(&lf);

	_tcscpy_s(lf.lfFaceName, _T("Arial"));

	pGroup2->AddSubItem(new CMFCPropertyGridFontProperty(_T("Font"), lf, CF_EFFECTS | CF_SCREENFONTS, _T("Specifies the default font for the window")));
	pGroup2->AddSubItem(new CMFCPropertyGridProperty(_T("Use System Font"), (_variant_t)true, _T("Specifies that the window uses MS Shell Dlg font")));

	m_wndPropList.AddProperty(pGroup2);

	CMFCPropertyGridProperty* pGroup3 = new CMFCPropertyGridProperty(_T("Misc"));
	pProp = new CMFCPropertyGridProperty(_T("(Name)"), _T("Application"));
	pProp->Enable(FALSE);
	pGroup3->AddSubItem(pProp);

	CMFCPropertyGridColorProperty* pColorProp = new CMFCPropertyGridColorProperty(_T("Window Color"), RGB(210, 192, 254), nullptr, _T("Specifies the default window color"));
	pColorProp->EnableOtherButton(_T("Other..."));
	pColorProp->EnableAutomaticButton(_T("Default"), ::GetSysColor(COLOR_3DFACE));
	pGroup3->AddSubItem(pColorProp);

	static const TCHAR szFilter[] = _T("Icon Files(*.ico)|*.ico|All Files(*.*)|*.*||");
	pGroup3->AddSubItem(new CMFCPropertyGridFileProperty(_T("Icon"), TRUE, _T(""), _T("ico"), 0, szFilter, _T("Specifies the window icon")));

	pGroup3->AddSubItem(new CMFCPropertyGridFileProperty(_T("Folder"), _T("c:\\")));

	m_wndPropList.AddProperty(pGroup3);

	CMFCPropertyGridProperty* pGroup4 = new CMFCPropertyGridProperty(_T("Hierarchy"));

	CMFCPropertyGridProperty* pGroup41 = new CMFCPropertyGridProperty(_T("First sub-level"));
	pGroup4->AddSubItem(pGroup41);

	CMFCPropertyGridProperty* pGroup411 = new CMFCPropertyGridProperty(_T("Second sub-level"));
	pGroup41->AddSubItem(pGroup411);

	pGroup411->AddSubItem(new CMFCPropertyGridProperty(_T("Item 1"), (_variant_t)_T("Value 1"), _T("This is a description")));
	pGroup411->AddSubItem(new CMFCPropertyGridProperty(_T("Item 2"), (_variant_t)_T("Value 2"), _T("This is a description")));
	pGroup411->AddSubItem(new CMFCPropertyGridProperty(_T("Item 3"), (_variant_t)_T("Value 3"), _T("This is a description")));

	pGroup4->Expand(FALSE);
	m_wndPropList.AddProperty(pGroup4);*/
}

void CPropertiesWnd::OnSetFocus(CWnd* pOldWnd)
{
	CDockablePane::OnSetFocus(pOldWnd);
	m_wndPropList.SetFocus();
}

void CPropertiesWnd::OnSettingChange(UINT uFlags, LPCTSTR lpszSection)
{
	CDockablePane::OnSettingChange(uFlags, lpszSection);
	SetPropListFont();
}

void CPropertiesWnd::SetPropListFont()
{
	::DeleteObject(m_fntPropList.Detach());

	LOGFONT lf;
	afxGlobalData.fontRegular.GetLogFont(&lf);

	NONCLIENTMETRICS info;
	info.cbSize = sizeof(info);

	afxGlobalData.GetNonClientMetrics(info);

	lf.lfHeight = info.lfMenuFont.lfHeight;
	lf.lfWeight = info.lfMenuFont.lfWeight;
	lf.lfItalic = info.lfMenuFont.lfItalic;

	m_fntPropList.CreateFontIndirect(&lf);

	m_wndPropList.SetFont(&m_fntPropList);
	//m_wndObjectCombo.SetFont(&m_fntPropList);
}


afx_msg LRESULT CPropertiesWnd::OnPropertyChanged(WPARAM wParam, LPARAM lParam)
{
	std::lock_guard<std::mutex> guard(g_mtx);
	CMFCPropertyGridProperty* pProp = (CMFCPropertyGridProperty*)lParam;
	if (pProp == NULL) { return 0; }
	CString name = pProp->GetName();
	CString value = (CString)pProp->GetValue();
	wstring wstr = value.GetString();
	string str(wstr.begin(), wstr.end());

	// Operate on the currently selected live object in the active document
	CMathExpression* pMath = nullptr;
	CVariable* pVar = nullptr;

	if (m_pCurrentItem == nullptr) return 0;

	if (m_nCurrentType == 0)
	{
		pMath = reinterpret_cast<CMathExpression*>(m_pCurrentItem);
		if (pMath == nullptr) return 0;

		if (name == L"Caption")
		{
			pMath->set_expression(str);
			m_currentStr = CA2W(str.c_str());
			CMFCApplication17Doc* pDoc = nullptr;
			if (AfxGetMainWnd() && AfxGetMainWnd()->IsKindOf(RUNTIME_CLASS(CMDIFrameWndEx)))
			{
				CMDIChildWnd* pChild = ((CMDIFrameWndEx*)AfxGetMainWnd())->MDIGetActive();
				if (pChild) pDoc = (CMFCApplication17Doc*)pChild->GetActiveDocument();
			}
			if (pDoc)
			{
				pMath->register_variables(pDoc->GetVariables());
			}
			::PostMessage(m_classViewWnd, WM_USER_NOTIFY, NULL, NULL);
		}
		else if (name == L"Type")
		{
			pMath->set_implicit(value == L"Implicit");
		}
		else if (name == L"Color")
		{
			long lcol = 0;
			COleVariant var = pProp->GetValue();
			try { var.ChangeType(VT_I4); lcol = var.lVal; }
			catch (...) { lcol = 0; }
			pMath->set_color((COLORREF)lcol);
		}
		else if (name == L"Left")
		{
			pMath->set_section_min(stof(str));
		}
		else if (name == L"Right")
		{
			pMath->set_section_max(stof(str));
		}
	}
	else if (m_nCurrentType == 1)
	{
		pVar = reinterpret_cast<CVariable*>(m_pCurrentItem);
		if (pVar == nullptr) return 0;

		if (name == L"Caption")
		{
			pVar->set_name(str);
			// Refresh expressions in the active document (they may reference this variable)
			CMFCApplication17Doc* pDoc = nullptr;
			if (AfxGetMainWnd() && AfxGetMainWnd()->IsKindOf(RUNTIME_CLASS(CMDIFrameWndEx)))
			{
				CMDIChildWnd* pChild = ((CMDIFrameWndEx*)AfxGetMainWnd())->MDIGetActive();
				if (pChild) pDoc = (CMFCApplication17Doc*)pChild->GetActiveDocument();
			}
			if (pDoc)
			{
				for (auto &exp : pDoc->GetMathExpressions())
				{
					exp.refresh();
					exp.register_variables(pDoc->GetVariables());
				}
			}
			m_currentStr = CA2W(str.c_str());
			::PostMessage(m_classViewWnd, WM_USER_NOTIFY, NULL, NULL);
		}
		else if (name == L"Value")
		{
			pVar->set_value(stof(str));
		}
		else if (name == L"Max")
		{
			pVar->set_section_max(stof(str));
		}
		else if (name == L"Min")
		{
			pVar->set_section_min(stof(str));
		}
		else if (name == L"Step")
		{
			pVar->set_step(stof(str));
		}
		else if (name == L"Action")
		{
			pVar->set_change(str == "Run");
		}
	}

	CMFCApplication17Doc* pActiveDoc = nullptr;
	if (AfxGetMainWnd() && AfxGetMainWnd()->IsKindOf(RUNTIME_CLASS(CMDIFrameWndEx)))
	{
		CMDIChildWnd* pChild = ((CMDIFrameWndEx*)AfxGetMainWnd())->MDIGetActive();
		if (pChild) pActiveDoc = (CMFCApplication17Doc*)pChild->GetActiveDocument();
	}
	if (pActiveDoc)
		pActiveDoc->SetModifiedFlag();

	::PostMessage(g_viewHwnd, WM_USER_NOTIFY, NULL, NULL);
	return 0;
}




afx_msg LRESULT CPropertiesWnd::OnUserSelect(WPARAM wParam, LPARAM lParam)
{
	std::lock_guard<std::mutex> guard(g_mtx);
	//TRACE(*(CString*)wParam);
	CMFCPropertyGridProperty* pGroup=m_wndPropList.GetProperty(0);
	CMFCPropertyGridProperty* pProp = NULL;
	CString str,captionStr;
	CMathExpression mathPara;
	CVariable varPara;
	if (pGroup != NULL) {
		m_pCurrentItem = (LPVOID)wParam;
		if (*(CString*)lParam == L"Function")
		{
			m_nCurrentType = 0;
			mathPara = *(CMathExpression*)wParam;
			captionStr = CA2W(mathPara.get_expression().c_str());
		}
		else if (*(CString*)lParam == L"Variable")
		{
			m_nCurrentType = 1;
			varPara = *(CVariable*)wParam;
			captionStr = CA2W(varPara.get_name().c_str());
		}
		else
		{
			m_wndPropList.RemoveAll();
			return 0;
		}
		m_wndPropList.RemoveAll();
		InitPropList();
		pGroup = m_wndPropList.GetProperty(0);
		if (pGroup == NULL) { return NULL; }
		for (int i = 0; i < pGroup->GetSubItemsCount(); i++)
		{
			pProp = pGroup->GetSubItem(i);
			if (pProp == NULL) { return NULL; }
			str = pProp->GetName();
			if (str == L"Caption")
			{
				pProp->SetValue(captionStr);
				m_currentStr = captionStr;
			}
			else if (str == L"Left")
			{
				pProp->SetValue((double)mathPara.get_section()[0]);
			}
			else if (str == L"Right")
			{
				pProp->SetValue((double)mathPara.get_section()[1]);
			}
			else if (str == L"Type")
			{
				pProp->SetValue(mathPara.is_implicit() ? _T("Implicit") : _T("Normal"));
			}
			else if (str == L"Color")
			{
				pProp->SetValue((long)mathPara.get_color());
			}
		}

	}
	return 0;

}

void CPropertiesWnd::OnTimer(UINT_PTR nIDEvent)
{
	std::lock_guard<std::mutex> guard(g_mtx);
	// TODO: Add your message handler code here and/or call default
	CMFCPropertyGridProperty* pGroup = m_wndPropList.GetProperty(0);
	CMFCPropertyGridProperty* pProp = NULL;
	if (nIDEvent == 1)
	{
		{
			CMFCApplication17Doc* pDoc = nullptr;
			if (AfxGetMainWnd() && AfxGetMainWnd()->IsKindOf(RUNTIME_CLASS(CMDIFrameWndEx)))
			{
				CMDIChildWnd* pChild = ((CMDIFrameWndEx*)AfxGetMainWnd())->MDIGetActive();
				if (pChild) pDoc = (CMFCApplication17Doc*)pChild->GetActiveDocument();
			}
			if (!pDoc) return;

			for (auto& a : pDoc->GetVariables())
			{
				if (a.is_change() == true)
				{
					pDoc->SetModifiedFlag();
					if (a.get_step() > 0) {
						if (a.get_value() < a.get_section()[1]&& a.get_value()+a.get_step()<= a.get_section()[1])
						{
							a.set_value(a.get_value() + a.get_step());
						}
						else
						{
							a.set_step((-1) * a.get_step());
						}
					}
					else if (a.get_step() < 0)
					{
						if (a.get_value() > a.get_section()[0] && a.get_value() + a.get_step() >= a.get_section()[0])
						{
							a.set_value(a.get_value() + a.get_step());
						}
						else
						{
							a.set_step((-1) * a.get_step());
						}
					}
					if (m_currentStr == CA2W(a.get_name().c_str()))
					{
						if (pGroup == NULL) { return; }
						for (int i = 0; i < pGroup->GetSubItemsCount(); i++)
						{
							pProp = pGroup->GetSubItem(i);
							if (pProp == NULL) { return; }
							CString str;
							if ((str=pProp->GetName()) == L"Value")
							{
								pProp->SetValue(a.get_value());

							}
						}
					}
					::PostMessage(g_viewHwnd, WM_USER_NOTIFY,NULL,NULL);
				}
			}
		}
	}
	CDockablePane::OnTimer(nIDEvent);
}

afx_msg LRESULT CPropertiesWnd::OnUserNotify(WPARAM wParam, LPARAM lParam)
{
	std::lock_guard<std::mutex> guard(g_mtx);
	CMFCPropertyGridProperty* pGroup = m_wndPropList.GetProperty(0);
	CMFCPropertyGridProperty* pProp = NULL;
	CMFCApplication17Doc* pDoc = nullptr;
	if (AfxGetMainWnd() && AfxGetMainWnd()->IsKindOf(RUNTIME_CLASS(CMDIFrameWndEx)))
	{
		CMDIChildWnd* pChild = ((CMDIFrameWndEx*)AfxGetMainWnd())->MDIGetActive();
		if (pChild) pDoc = (CMFCApplication17Doc*)pChild->GetActiveDocument();
	}
	if (!pDoc) return 0;

	for (auto& a : pDoc->GetVariables())
	{
		if (m_currentStr == CA2W(a.get_name().c_str()))
		{
			if (pGroup == NULL) { return 0; }
			for (int i = 0; i < pGroup->GetSubItemsCount(); i++)
			{
				pProp = pGroup->GetSubItem(i);
				if (pProp == NULL) { return 0; }
				CString str;
				if ((str = pProp->GetName()) == L"Action")
				{
					if (a.is_change() == true)
					{
						pProp->SetValue(L"Run");
						::SetTimer(this->GetSafeHwnd(), 1, 50, NULL);
					}
					else if (a.is_change() == false)
					{
						pProp->SetValue(L"Pause");
						::KillTimer(this->GetSafeHwnd(), 1);
					}
					//TODO:respond to the script message
				}
			}
		}
	}
	return 0;
	}
