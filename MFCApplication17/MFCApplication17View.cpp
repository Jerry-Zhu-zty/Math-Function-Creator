
// MFCApplication17View.cpp : implementation of the CMFCApplication17View class
//

#include "pch.h"
#include "framework.h"
// SHARED_HANDLERS can be defined in an ATL project implementing preview, thumbnail
// and search filter handlers and allows sharing of document code with that project.
#ifndef SHARED_HANDLERS
#include "MFCApplication17.h"
#endif

#include "MFCApplication17Doc.h"
#include "MFCApplication17View.h"
#include "MainFrm.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// CMFCApplication17View

IMPLEMENT_DYNCREATE(CMFCApplication17View, CView)

BEGIN_MESSAGE_MAP(CMFCApplication17View, CView)
	// Standard printing commands
	ON_COMMAND(ID_FILE_PRINT, &CView::OnFilePrint)
	ON_COMMAND(ID_FILE_PRINT_DIRECT, &CView::OnFilePrint)
	ON_COMMAND(ID_FILE_PRINT_PREVIEW, &CMFCApplication17View::OnFilePrintPreview)
	ON_WM_CONTEXTMENU()
	ON_WM_RBUTTONUP()
	ON_MESSAGE(WM_USER_NOTIFY, &CMFCApplication17View::OnUserNotify)
	ON_WM_KEYDOWN()
	ON_WM_MOUSEWHEEL()
	ON_WM_MOUSEMOVE()
	ON_COMMAND(ID_HOME, &CMFCApplication17View::OnHome)
	ON_WM_LBUTTONDOWN()
	ON_COMMAND(ID_SHOWPT, &CMFCApplication17View::OnShowpt)
	ON_COMMAND(ID_BUTTONRUN, &CMFCApplication17View::OnButtonrun)
	ON_COMMAND(ID_BUTTONPAUSE, &CMFCApplication17View::OnButtonpause)
	ON_COMMAND(ID_BUTTONRUNSCRIPT, &CMFCApplication17View::OnButtonrunscript)
	ON_COMMAND(ID_BUTTONOPTION, &CMFCApplication17View::OnButtonoption)
END_MESSAGE_MAP()

// CMFCApplication17View construction/destruction

CMFCApplication17View::CMFCApplication17View() noexcept
{
	// TODO: add construction code here
	m_pMemoryDC = NULL;

}

CMFCApplication17View::~CMFCApplication17View()
{
	if (m_pMemoryDC != NULL)
	{
		if (m_memBitmap.GetSafeHandle() != NULL)
		{
			if (m_hOldBitmap != NULL)
				::SelectObject(m_pMemoryDC->GetSafeHdc(), m_hOldBitmap);
			m_memBitmap.DeleteObject();
		}
		delete m_pMemoryDC;
		m_pMemoryDC = NULL;
	}
}

void CMFCApplication17View::OnInitialUpdate()
{
	CView::OnInitialUpdate();
	CMainFrame* pFrame = dynamic_cast<CMainFrame*>(AfxGetMainWnd());
	CMDIChildWnd* pActiveChild = pFrame == nullptr ? nullptr : pFrame->MDIGetActive();
	if (pFrame != nullptr && pActiveChild != nullptr && pActiveChild->GetActiveDocument() == GetDocument())
	{
		pFrame->m_wndRichEditPane.SaveScriptToDocument();
		pFrame->m_wndRichEditPane.SetScriptText(GetDocument(), GetDocument()->GetScript());
	}
	// Notify ClassView and Properties to refresh for this document
	if (g_classViewWnd != NULL)
		::PostMessage(g_classViewWnd, WM_USER_NOTIFY, NULL, NULL);
	if (g_propertiesViewWnd != NULL)
		::PostMessage(g_propertiesViewWnd, WM_USER_NOTIFY, NULL, NULL);
}

void CMFCApplication17View::OnActivateView(BOOL bActivate, CView* pActivateView, CView* pDeactivateView)
{
	CView::OnActivateView(bActivate, pActivateView, pDeactivateView);
	if (!bActivate)
		return;

	CMainFrame* pFrame = dynamic_cast<CMainFrame*>(AfxGetMainWnd());
	if (pFrame == nullptr)
		return;

	CMFCApplication17View* pPreviousView = DYNAMIC_DOWNCAST(CMFCApplication17View, pDeactivateView);
	CMFCApplication17Doc* pPreviousDoc = pPreviousView == nullptr ? nullptr : pPreviousView->GetDocument();
	pFrame->UpdateDocumentPanes(GetDocument(), pPreviousDoc);
}

BOOL CMFCApplication17View::PreCreateWindow(CREATESTRUCT& cs)
{
	// TODO: Modify the Window class or styles here by modifying
	//  the CREATESTRUCT cs

	return CView::PreCreateWindow(cs);
}

// CMFCApplication17View drawing

void CMFCApplication17View::OnDraw(CDC* pDC)
{
	CMFCApplication17Doc* pDoc = GetDocument();
	ASSERT_VALID(pDoc);
	if (!pDoc)
		return;
	std::lock_guard<std::mutex> guard(g_mtx);
	g_viewHwnd = this->GetSafeHwnd();

	CRect rc;
	CPoint point, resPt;
	CString str;
	CPen penPoint;
	penPoint.CreatePen(PS_SOLID, 2, RGB(255, 0, 0));
	CBrush brushPoint;
	brushPoint.CreateSolidBrush(RGB(255, 0, 0));
	GetClientRect(&rc);
	//pDC->SetWindowOrg(500, 500);
	//pDC->Ellipse(-50, -50, 50, 50);
	m_coordinate.SetZeroPt(m_nOffsetX,m_nOffsetY);
	m_coordinate.SetBorder(rc);
	if (m_pMemoryDC == NULL)
	{
		m_pMemoryDC = new CDC;
		m_pMemoryDC->CreateCompatibleDC(pDC);
		m_memBitmap.CreateCompatibleBitmap(pDC, 3000, 3000);
		m_hOldBitmap = ::SelectObject(m_pMemoryDC->GetSafeHdc(), m_memBitmap.GetSafeHandle());
		m_pMemoryDC->FillSolidRect(0, 0, 3000, 3000, RGB(255, 255, 255));

	}
	else
	{
		m_pMemoryDC->FillSolidRect(0, 0, 3000, 3000, RGB(255, 255, 255));
	}
	
	m_coordinate.DrawCoordinate(m_pMemoryDC);
	if (m_bShowPt)
	{

		::GetCursorPos(&point);
		ScreenToClient(&point);
		CBrush* pOldPtBrush = m_pMemoryDC->SelectObject(&brushPoint);
		CPen* pOldPtPen = m_pMemoryDC->SelectObject(&penPoint);

		CMFCApplication17Doc* pDoc = GetDocument();
		if (pDoc)
		{
			for (auto& a : pDoc->GetMathExpressions())
			{
				if (a.is_implicit())
					continue;
				resPt.x = point.x;
				if (!isnan(a.result((point.x - m_nOffsetX) * m_dZoom)))
				{
					resPt.y = m_nOffsetY + (-1) * (a.result((point.x - m_nOffsetX) * m_dZoom)) / m_dZoom;
					if (!isnan((double)resPt.y) && !isinf((double)resPt.y))
					{
						str.Format(L"%f,%f", (point.x - m_nOffsetX) * m_dZoom, (-1) * (resPt.y - m_nOffsetY) * m_dZoom);
						m_pMemoryDC->TextOut(resPt.x + 20, resPt.y, str);
						m_pMemoryDC->Ellipse(resPt.x - 5, resPt.y - 5, resPt.x + 5, resPt.y + 5);
					}
				}
			}

		}
		m_pMemoryDC->SelectObject(pOldPtBrush);
		m_pMemoryDC->SelectObject(pOldPtPen);
	}

	CPen oldPen;
	CBrush oldBrush;
	oldBrush.CreateSolidBrush(RGB(255, 255, 255));
	oldPen.CreatePen(0, 1, RGB(0, 0, 0));
	CPen* pPrevPen = m_pMemoryDC->SelectObject(&oldPen);
	CBrush* pPrevBrush = m_pMemoryDC->SelectObject(&oldBrush);

	//DrawFunc(m_pMemoryDC);
	

	if (pDoc)
	{
		for (auto& exp : pDoc->GetMathExpressions())
		{
			if (exp.is_implicit())
				exp.draw_implicit_function(m_pMemoryDC, m_coordinate);
			else
				exp.draw_function(m_pMemoryDC, m_coordinate);
		}
	}
	
	pDC->BitBlt(0, 0, rc.Width(), rc.Height(), m_pMemoryDC, 0, 0, SRCCOPY);

	m_pMemoryDC->SelectObject(pPrevBrush);
	m_pMemoryDC->SelectObject(pPrevPen);
	// TODO: add draw code for native data here
}


// CMFCApplication17View printing


void CMFCApplication17View::OnFilePrintPreview()
{
#ifndef SHARED_HANDLERS
	AFXPrintPreview(this);
#endif
}

BOOL CMFCApplication17View::OnPreparePrinting(CPrintInfo* pInfo)
{
	// default preparation
	return DoPreparePrinting(pInfo);
}

void CMFCApplication17View::OnBeginPrinting(CDC* /*pDC*/, CPrintInfo* /*pInfo*/)
{
	// TODO: add extra initialization before printing
}

void CMFCApplication17View::OnEndPrinting(CDC* /*pDC*/, CPrintInfo* /*pInfo*/)
{
	// TODO: add cleanup after printing
}

void CMFCApplication17View::OnRButtonUp(UINT /* nFlags */, CPoint point)
{
	ClientToScreen(&point);
	OnContextMenu(this, point);
}

void CMFCApplication17View::OnContextMenu(CWnd* /* pWnd */, CPoint point)
{
#ifndef SHARED_HANDLERS
	theApp.GetContextMenuManager()->ShowPopupMenu(IDR_POPUP_EDIT, point.x, point.y, this, TRUE);
#endif
}


// CMFCApplication17View diagnostics

#ifdef _DEBUG
void CMFCApplication17View::AssertValid() const
{
	CView::AssertValid();
}

void CMFCApplication17View::Dump(CDumpContext& dc) const
{
	CView::Dump(dc);
}

CMFCApplication17Doc* CMFCApplication17View::GetDocument() const // non-debug version is inline
{
	ASSERT(m_pDocument->IsKindOf(RUNTIME_CLASS(CMFCApplication17Doc)));
	return (CMFCApplication17Doc*)m_pDocument;
}
#endif //_DEBUG


// CMFCApplication17View message handlers


afx_msg LRESULT CMFCApplication17View::OnUserNotify(WPARAM wParam, LPARAM lParam)
{
	//AfxMessageBox(*(CString*)wParam+(CString)(*(COleVariant*)lParam));
	Invalidate(0);
	return 0;
}


void CMFCApplication17View::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	// TODO: Add your message handler code here and/or call default	
	switch (nChar)
	{
	case VK_RIGHT:
		//AfxMessageBox(L"");
		m_nOffsetX-=50;
		break;
	case VK_LEFT:
		m_nOffsetX+=50;
		break;
	case VK_DOWN:
		m_nOffsetY-=50;
		break;
	case VK_UP:
		m_nOffsetY+=50;
		break;
	default:
		break;
	}
	Invalidate(0);
	CView::OnKeyDown(nChar, nRepCnt, nFlags);
}


BOOL CMFCApplication17View::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
	// TODO: Add your message handler code here and/or call default

	if (zDelta < 0)
		m_dZoom *= 2;
	else
		m_dZoom /= 2;
	m_coordinate.SetScale(m_dZoom);

	Invalidate(0);
	return CView::OnMouseWheel(nFlags, zDelta, pt);
}

void CMFCApplication17View::OnMouseMove(UINT nFlags, CPoint point)
{
	// TODO: Add your message handler code here and/or call default
	if (GetAsyncKeyState(VK_LBUTTON))
	{
		if (m_lastMousePt != CPoint(0, 0) && m_lastMousePt != point)
		{
			m_nOffsetX += point.x - m_lastMousePt.x;
			m_nOffsetY += point.y - m_lastMousePt.y;
			Invalidate(0);
		}
		m_lastMousePt = point;
	}
	else
	{
		if (m_lastMousePt != CPoint(0, 0))
		{
			m_lastMousePt.SetPoint(0, 0);
			Invalidate(0);
		}
		if (m_bShowPt)
			Invalidate(0);
	}
	CView::OnMouseMove(nFlags, point);
}


void CMFCApplication17View::OnHome()
{
	m_nOffsetX = 500;
	m_nOffsetY = 500;
	m_dZoom = 10;
	Invalidate(0);
	// TODO: Add your command handler code here
}


void CMFCApplication17View::OnLButtonDown(UINT nFlags, CPoint point)
{
	// TODO: Add your message handler code here and/or call default

	CView::OnLButtonDown(nFlags, point);
}


void CMFCApplication17View::OnShowpt()
{
	m_bShowPt = !m_bShowPt;
	Invalidate(0);
	// TODO: Add your command handler code here
}


void CMFCApplication17View::OnButtonrun()
{

	CMFCApplication17Doc* pDoc = GetDocument();
	if (pDoc)
	{
		for (auto& a : pDoc->GetVariables())
		{
			a.set_change(true);
		}
		pDoc->SetModifiedFlag();
	}
	::PostMessage(g_propertiesViewWnd, WM_USER_NOTIFY, NULL, NULL);
	::PostMessage(g_classViewWnd, WM_USER_NOTIFY, NULL, NULL);
	// TODO: Add your command handler code here
}


void CMFCApplication17View::OnButtonpause()
{
	std::lock_guard<std::mutex> guard(g_mtx);
	CMFCApplication17Doc* pDoc = GetDocument();
	if (pDoc)
	{
		for (auto& a : pDoc->GetVariables())
		{
			a.set_change(false);
		}
		pDoc->SetModifiedFlag();
	}
	::PostMessage(g_propertiesViewWnd, WM_USER_NOTIFY, NULL, NULL);
	// TODO: Add your command handler code here
}


void CMFCApplication17View::OnButtonrunscript()
{
	//::PostMessage(g_propertiesViewWnd, WM_USER_NOTIFY, NULL, NULL);
	CMFCApplication17Doc* pDoc = GetDocument();
	if (pDoc == nullptr)
		return;

	CMainFrame* pFrame = dynamic_cast<CMainFrame*>(AfxGetMainWnd());
	if (pFrame != nullptr)
	{
		const std::string editedScript = pFrame->m_wndRichEditPane.GetScriptText();
		if (editedScript != pDoc->GetScript())
		{
			pDoc->SetScript(editedScript);
			pDoc->SetModifiedFlag();
		}
	}

	const std::string script = pDoc->GetScript();
	std::unique_ptr<CScriptEngine> pScript(new CScriptEngine(m_pMemoryDC, m_coordinate, pDoc));
	g_thread = thread([pScript = std::move(pScript), script]() mutable {
		pScript->Run(script);
		});
	g_thread.detach();
	::PostMessage(g_classViewWnd, WM_USER_NOTIFY, NULL, NULL);
	// TODO: Add your command handler code here
}

void CMFCApplication17View::OnButtonoption()
{
	COptionDlg dlg;
	dlg.DoModal();
	// TODO: Add your command handler code here
}
