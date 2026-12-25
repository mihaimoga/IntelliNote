/* Copyright (C) 2022-2027 Stefan-Mihai MOGA
This file is part of IntelliNote application developed by Stefan-Mihai MOGA.
IntelliNote is an alternative Windows version to the famous Microsoft OneNote!

IntelliNote is free software: you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the Open
Source Initiative, either version 3 of the License, or any later version.

IntelliNote is distributed in the hope that it will be useful, but
WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with
IntelliNote. If not, see <http://www.opensource.org/licenses/gpl-3.0.html>*/

// IntelliNoteView.cpp : implementation of the CIntelliNoteView class
//

#include "pch.h"
#include "framework.h"
// SHARED_HANDLERS can be defined in an ATL project implementing preview, thumbnail
// and search filter handlers and allows sharing of document code with that project.
#ifndef SHARED_HANDLERS
#include "IntelliNote.h"
#endif

#include "IntelliNoteDoc.h"
#include "CntrItem.h"
#include "resource.h"
#include "IntelliNoteView.h"

#include <algorithm>
#include <tom.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CIntelliNoteView

IMPLEMENT_DYNCREATE(CIntelliNoteView, CRichEditView)

BEGIN_MESSAGE_MAP(CIntelliNoteView, CRichEditView)
	ON_WM_DESTROY()
	// Standard printing commands
	ON_COMMAND(ID_FILE_PRINT, &CRichEditView::OnFilePrint)
	ON_COMMAND(ID_FILE_PRINT_DIRECT, &CRichEditView::OnFilePrint)
	ON_COMMAND(ID_FILE_PRINT_PREVIEW, &CIntelliNoteView::OnFilePrintPreview)
	ON_WM_CONTEXTMENU()
	ON_WM_RBUTTONUP()
	ON_WM_KEYDOWN()
	ON_COMMAND(ID_DATE_TIME, &CIntelliNoteView::OnDateTime)
	ON_COMMAND(ID_UNDO, &CIntelliNoteView::OnUndo)
	ON_UPDATE_COMMAND_UI(ID_UNDO, &CIntelliNoteView::OnUpdateUndo)
	ON_COMMAND(ID_REDO, &CIntelliNoteView::OnRedo)
	ON_UPDATE_COMMAND_UI(ID_REDO, &CIntelliNoteView::OnUpdateRedo)
	// Text formatting commands of the Font and Paragraph ribbon panels
	ON_COMMAND(ID_FORMAT_FONT_NAME, &CIntelliNoteView::OnFormatFontName)
	ON_UPDATE_COMMAND_UI(ID_FORMAT_FONT_NAME, &CIntelliNoteView::OnUpdateFormatFontName)
	ON_COMMAND(ID_FORMAT_FONT_SIZE, &CIntelliNoteView::OnFormatFontSize)
	ON_UPDATE_COMMAND_UI(ID_FORMAT_FONT_SIZE, &CIntelliNoteView::OnUpdateFormatFontSize)
	ON_COMMAND_RANGE(ID_CHAR_BOLD, ID_CHAR_STRIKEOUT, &CIntelliNoteView::OnFormatCharEffect)
	ON_UPDATE_COMMAND_UI_RANGE(ID_CHAR_BOLD, ID_CHAR_STRIKEOUT, &CIntelliNoteView::OnUpdateFormatCharEffect)
	ON_COMMAND_RANGE(ID_CHAR_TEXT_COLOR, ID_CHAR_HIGHLIGHT_COLOR, &CIntelliNoteView::OnFormatColor)
	ON_UPDATE_COMMAND_UI_RANGE(ID_CHAR_TEXT_COLOR, ID_CHAR_HIGHLIGHT_COLOR, &CIntelliNoteView::OnUpdateFormatColor)
	ON_COMMAND_RANGE(ID_PARA_LEFT, ID_PARA_JUSTIFY, &CIntelliNoteView::OnFormatParaAlign)
	ON_UPDATE_COMMAND_UI_RANGE(ID_PARA_LEFT, ID_PARA_JUSTIFY, &CIntelliNoteView::OnUpdateFormatParaAlign)
	ON_COMMAND_RANGE(ID_PARA_BULLETS, ID_PARA_NUMBERING, &CIntelliNoteView::OnFormatParaList)
	ON_UPDATE_COMMAND_UI_RANGE(ID_PARA_BULLETS, ID_PARA_NUMBERING, &CIntelliNoteView::OnUpdateFormatParaList)
	ON_COMMAND_RANGE(ID_PARA_INDENT_DECREASE, ID_PARA_INDENT_INCREASE, &CIntelliNoteView::OnFormatParaIndent)
	ON_UPDATE_COMMAND_UI_RANGE(ID_PARA_INDENT_DECREASE, ID_PARA_INDENT_INCREASE, &CIntelliNoteView::OnUpdateFormatParaIndent)
	// Text statistics of the status bar and zoom commands of the View ribbon panel
	ON_CONTROL_REFLECT_EX(EN_CHANGE, &CIntelliNoteView::OnTextChange)
	ON_COMMAND_RANGE(ID_VIEW_ZOOM_IN, ID_VIEW_ZOOM_RESET, &CIntelliNoteView::OnViewZoom)
	ON_UPDATE_COMMAND_UI_RANGE(ID_VIEW_ZOOM_IN, ID_VIEW_ZOOM_RESET, &CIntelliNoteView::OnUpdateViewZoom)
END_MESSAGE_MAP()

// CIntelliNoteView construction/destruction

CIntelliNoteView::CIntelliNoteView() noexcept
{
	// TODO: add construction code here

}

CIntelliNoteView::~CIntelliNoteView()
{
}

BOOL CIntelliNoteView::PreCreateWindow(CREATESTRUCT& cs)
{
	// TODO: Modify the Window class or styles here by modifying
	//  the CREATESTRUCT cs

	return CRichEditView::PreCreateWindow(cs);
}

void CIntelliNoteView::OnInitialUpdate()
{
	CRichEditView::OnInitialUpdate();

	// The document is loaded before the first update
	m_bTextScanned = false;

	// Set the printing margins (720 twips = 1/2 inch)
	SetMargins(CRect(720, 720, 720, 720));
}

// CIntelliNoteView printing

void CIntelliNoteView::OnFilePrintPreview()
{
#ifndef SHARED_HANDLERS
	AFXPrintPreview(this);
#endif
}

BOOL CIntelliNoteView::OnPreparePrinting(CPrintInfo* pInfo)
{
	// default preparation
	return DoPreparePrinting(pInfo);
}

void CIntelliNoteView::OnDestroy()
{
	// Deactivate the item on destruction; this is important
	// when a splitter view is being used
   COleClientItem* pActiveItem = GetDocument()->GetInPlaceActiveItem(this);
   if (pActiveItem != nullptr && pActiveItem->GetActiveView() == this)
   {
      pActiveItem->Deactivate();
      ASSERT(GetDocument()->GetInPlaceActiveItem(this) == nullptr);
   }
   CRichEditView::OnDestroy();
}

void CIntelliNoteView::OnRButtonUp(UINT /* nFlags */, CPoint point)
{
	ClientToScreen(&point);
	OnContextMenu(this, point);
}

void CIntelliNoteView::OnContextMenu(CWnd* /* pWnd */, CPoint point)
{
	UNREFERENCED_PARAMETER(point);
#ifndef SHARED_HANDLERS
	theApp.GetContextMenuManager()->ShowPopupMenu(IDR_POPUP_EDIT, point.x, point.y, this, TRUE);
#endif
}

void CIntelliNoteView::OnKeyDown(UINT /* nChar */, UINT /* nRepCnt */, UINT /* nFlags */)
{
	Default();

	// The hotkeys of the rich edit control (Ctrl+B, Ctrl+E, ...) change the formatting
	// without changing the selection, so the cached formats must be read again
	m_bSyncCharFormat = TRUE;
	m_bSyncParaFormat = TRUE;
}

// CIntelliNoteView diagnostics

#ifdef _DEBUG
void CIntelliNoteView::AssertValid() const
{
	CRichEditView::AssertValid();
}

void CIntelliNoteView::Dump(CDumpContext& dc) const
{
	CRichEditView::Dump(dc);
}

CIntelliNoteDoc* CIntelliNoteView::GetDocument() const // non-debug version is inline
{
	ASSERT(m_pDocument->IsKindOf(RUNTIME_CLASS(CIntelliNoteDoc)));
	return (CIntelliNoteDoc*)m_pDocument;
}
#endif //_DEBUG

// CIntelliNoteView message handlers

void CIntelliNoteView::OnDateTime()
{
	SYSTEMTIME sysTime;
	TCHAR lpszBuffer[0x100] = { 0, };
	TCHAR lpszDayOfWeek[0x100] = { 0, };
	TCHAR lpszMonth[0x100] = { 0, };
	GetLocalTime(&sysTime);

	switch (sysTime.wDayOfWeek)
	{
		case 0:
			_tcscpy_s(lpszDayOfWeek, _countof(lpszDayOfWeek), _T("Sunday"));
			break;
		case 1:
			_tcscpy_s(lpszDayOfWeek, _countof(lpszDayOfWeek), _T("Monday"));
			break;
		case 2:
			_tcscpy_s(lpszDayOfWeek, _countof(lpszDayOfWeek), _T("Tuesday"));
			break;
		case 3:
			_tcscpy_s(lpszDayOfWeek, _countof(lpszDayOfWeek), _T("Wednesday"));
			break;
		case 4:
			_tcscpy_s(lpszDayOfWeek, _countof(lpszDayOfWeek), _T("Thursday"));
			break;
		case 5:
			_tcscpy_s(lpszDayOfWeek, _countof(lpszDayOfWeek), _T("Friday"));
			break;
		case 6:
			_tcscpy_s(lpszDayOfWeek, _countof(lpszDayOfWeek), _T("Saturday"));
			break;
	}

	switch (sysTime.wMonth)
	{
		case 1:
			_tcscpy_s(lpszMonth, _countof(lpszMonth), _T("January"));
			break;
		case 2:
			_tcscpy_s(lpszMonth, _countof(lpszMonth), _T("February"));
			break;
		case 3:
			_tcscpy_s(lpszMonth, _countof(lpszMonth), _T("March"));
			break;
		case 4:
			_tcscpy_s(lpszMonth, _countof(lpszMonth), _T("April"));
			break;
		case 5:
			_tcscpy_s(lpszMonth, _countof(lpszMonth), _T("May"));
			break;
		case 6:
			_tcscpy_s(lpszMonth, _countof(lpszMonth), _T("June"));
			break;
		case 7:
			_tcscpy_s(lpszMonth, _countof(lpszMonth), _T("July"));
			break;
		case 8:
			_tcscpy_s(lpszMonth, _countof(lpszMonth), _T("August"));
			break;
		case 9:
			_tcscpy_s(lpszMonth, _countof(lpszMonth), _T("September"));
			break;
		case 10:
			_tcscpy_s(lpszMonth, _countof(lpszMonth), _T("October"));
			break;
		case 11:
			_tcscpy_s(lpszMonth, _countof(lpszMonth), _T("November"));
			break;
		case 12:
			_tcscpy_s(lpszMonth, _countof(lpszMonth), _T("December"));
			break;
	}

	_stprintf_s(lpszBuffer, _countof(lpszBuffer), _T("%s, %s %d, %d %02d:%02d:%02d"), lpszDayOfWeek, lpszMonth, sysTime.wDay, sysTime.wYear, sysTime.wHour, sysTime.wMinute, sysTime.wSecond);
	CRichEditCtrl& pCtrl = GetRichEditCtrl();
	pCtrl.ReplaceSel(CString(lpszBuffer));
}

void CIntelliNoteView::OnUndo()
{
	CRichEditCtrl& pCtrl = GetRichEditCtrl();
	pCtrl.Undo();
	m_bSyncCharFormat = TRUE;
	m_bSyncParaFormat = TRUE;
}

void CIntelliNoteView::OnUpdateUndo(CCmdUI *pCmdUI)
{
	CRichEditCtrl& pCtrl = GetRichEditCtrl();
	pCmdUI->Enable(pCtrl.CanUndo());
}

void CIntelliNoteView::OnRedo()
{
	CRichEditCtrl& pCtrl = GetRichEditCtrl();
	pCtrl.Redo();
	m_bSyncCharFormat = TRUE;
	m_bSyncParaFormat = TRUE;
}

void CIntelliNoteView::OnUpdateRedo(CCmdUI *pCmdUI)
{
	CRichEditCtrl& pCtrl = GetRichEditCtrl();
	pCmdUI->Enable(pCtrl.CanRedo());
}

// Text formatting commands of the Font and Paragraph panels of the ribbon

namespace
{
	constexpr LONG kIndentStep = 720; // half an inch, in twips
	constexpr LONG kMaxIndent = 14400; // ten inches, in twips

	DWORD GetCharEffect(UINT nID)
	{
		switch (nID)
		{
			case ID_CHAR_BOLD:
				return CFE_BOLD;
			case ID_CHAR_ITALIC:
				return CFE_ITALIC;
			case ID_CHAR_UNDERLINE:
				return CFE_UNDERLINE;
			default:
				return CFE_STRIKEOUT;
		}
	}

	WORD GetParaAlignment(UINT nID)
	{
		switch (nID)
		{
			case ID_PARA_CENTER:
				return PFA_CENTER;
			case ID_PARA_RIGHT:
				return PFA_RIGHT;
			case ID_PARA_JUSTIFY:
				return PFA_JUSTIFY;
			default:
				return PFA_LEFT;
		}
	}

	WORD GetListType(UINT nID)
	{
		if (nID == ID_PARA_BULLETS)
		{
			return PFN_BULLET;
		}
		return PFN_ARABIC;
	}

#ifndef SHARED_HANDLERS
	using CRibbonElements = CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>;

	// What a font box of the ribbon showed when it was last synchronized, and for which selection of which view.
	// A box that shows something else holds an entry of the user that is not applied yet.
	struct CBoxState
	{
		const CRichEditView* pView = nullptr;
		CHARRANGE range = { 0, 0 };
		CString strShown;
	};

	CBoxState g_nameBox;
	CBoxState g_sizeBox;

	CBoxState& GetBoxState(UINT nID)
	{
		return (nID == ID_FORMAT_FONT_NAME) ? g_nameBox : g_sizeBox;
	}

	void GetRibbonElements(const CWnd* pView, UINT nID, CRibbonElements& arElements)
	{
		CMDIFrameWndEx* pFrame = DYNAMIC_DOWNCAST(CMDIFrameWndEx, pView->GetTopLevelFrame());
		CMFCRibbonBar* pRibbonBar = (pFrame != nullptr) ? pFrame->GetRibbonBar() : nullptr;
		if (pRibbonBar != nullptr)
		{
			pRibbonBar->GetElementsByID(nID, arElements);
		}
	}

	CMFCRibbonComboBox* FindCombo(const CWnd* pView, UINT nID, bool* pbEditing = nullptr)
	{
		CRibbonElements arElements;
		GetRibbonElements(pView, nID, arElements);

		CMFCRibbonComboBox* pCombo = nullptr;
		bool bEditing = false;
		for (INT_PTR nIndex = 0; nIndex < arElements.GetSize(); nIndex++)
		{
			CMFCRibbonComboBox* pElement = DYNAMIC_DOWNCAST(CMFCRibbonComboBox, arElements[nIndex]);
			if (pElement != nullptr)
			{
				bEditing = bEditing || pElement->HasFocus();
				if (pCombo == nullptr)
				{
					pCombo = pElement;
				}
			}
		}
		if (pbEditing != nullptr)
		{
			*pbEditing = bEditing;
		}
		return pCombo;
	}

	bool GetRibbonColor(const CWnd* pView, UINT nID, COLORREF& color)
	{
		CRibbonElements arElements;
		GetRibbonElements(pView, nID, arElements);

		for (INT_PTR nIndex = 0; nIndex < arElements.GetSize(); nIndex++)
		{
			const CMFCRibbonColorButton* pButton = DYNAMIC_DOWNCAST(CMFCRibbonColorButton, arElements[nIndex]);
			if (pButton != nullptr)
			{
				color = pButton->GetColor();
				return true;
			}
		}
		return false;
	}

	void ShowInCombo(CMFCRibbonComboBox* pCombo, const CString& strText)
	{
		const int nIndex = pCombo->FindItem(strText);
		if (nIndex >= 0)
		{
			pCombo->SelectItem(nIndex);
		}
		else
		{
			pCombo->SelectItem(-1);
			pCombo->SetEditText(strText);
		}
	}

	void RememberBox(const CRichEditView* pView, UINT nID, const CString& strShown)
	{
		CBoxState& state = GetBoxState(nID);
		state.pView = pView;
		pView->GetRichEditCtrl().GetSel(state.range);
		state.strShown = strShown;
	}

	// The user entered or picked something in the box, or the box lost the focus without a change
	bool IsBoxEdited(const CMFCRibbonComboBox* pCombo, UINT nID)
	{
		CString strText = pCombo->GetEditText();
		strText.Trim();
		return strText.CompareNoCase(GetBoxState(nID).strShown) != 0;
	}

	// An entry of the user is stale when the selection changed after the box was last synchronized,
	// e.g. when the box lost the focus because the user clicked on another place of the document
	bool IsSelectionRemembered(const CRichEditView* pView, UINT nID)
	{
		const CBoxState& state = GetBoxState(nID);
		CHARRANGE range = { 0, 0 };
		pView->GetRichEditCtrl().GetSel(range);
		return state.pView == pView && range.cpMin == state.range.cpMin && range.cpMax == state.range.cpMax;
	}

	// Shows a text in a font box and remembers it as the format of the current selection
	void ShowInBox(const CRichEditView* pView, UINT nID, const CString& strText)
	{
		CMFCRibbonComboBox* pCombo = FindCombo(pView, nID);
		if (pCombo != nullptr)
		{
			ShowInCombo(pCombo, strText);
		}
		RememberBox(pView, nID, strText);
	}

	// Shows the format of the selection in a font box, unless the user is working with the box
	void SyncBox(const CRichEditView* pView, UINT nID, const CString& strText)
	{
		bool bFocused = false;
		CMFCRibbonComboBox* pCombo = FindCombo(pView, nID, &bFocused);
		if (pCombo == nullptr || bFocused)
		{
			return;
		}

		// The command that applies an entry of the user is posted by the box and arrives after this update
		if (IsBoxEdited(pCombo, nID) && IsSelectionRemembered(pView, nID))
		{
			return;
		}

		if (pCombo->GetEditText().CompareNoCase(strText) != 0)
		{
			ShowInCombo(pCombo, strText);
		}
		RememberBox(pView, nID, strText);
	}

	CString GetFaceName(const CHARFORMAT2& cf)
	{
		if (cf.dwMask & CFM_FACE)
		{
			return CString(cf.szFaceName);
		}
		return CString();
	}

	CString FormatFontSize(LONG nHeight)
	{
		CString strSize;
		strSize.Format(_T("%g"), nHeight / 20.0);
		return strSize;
	}

	CString GetSizeText(const CHARFORMAT2& cf)
	{
		if (cf.dwMask & CFM_SIZE)
		{
			return FormatFontSize(cf.yHeight);
		}
		return CString();
	}

	// Returns the size in twips, or 0 if the text is not a valid size in points
	LONG ParseFontSize(const CString& strSize)
	{
		CString strText(strSize);
		strText.Trim();
		strText.Replace(_T(','), _T('.'));

		LPTSTR pszEnd = nullptr;
		const double dPoints = _tcstod(strText, &pszEnd);
		if (strText.IsEmpty() || *pszEnd != _T('\0') || !(dPoints >= 1.0 && dPoints <= 1638.0))
		{
			return 0;
		}

		// The RTF format stores the size in half points
		return static_cast<LONG>(dPoints * 2.0 + 0.5) * 10;
	}
#endif
}

void CIntelliNoteView::OnFormatFontName()
{
#ifndef SHARED_HANDLERS
	CMFCRibbonFontComboBox* pCombo = DYNAMIC_DOWNCAST(CMFCRibbonFontComboBox, FindCombo(this, ID_FORMAT_FONT_NAME));
	if (pCombo == nullptr || !IsBoxEdited(pCombo, ID_FORMAT_FONT_NAME))
	{
		return;
	}

	CHARFORMAT2 cfSelection = {};
	GetRichEditCtrl().GetSelectionCharFormat(cfSelection);

	CString strName = pCombo->GetEditText();
	strName.Trim();
	const int nIndex = pCombo->FindItem(strName);
	const CMFCFontInfo* pFont = (nIndex >= 0) ? pCombo->GetFontDesc(nIndex) : nullptr;
	if (pFont == nullptr || !IsSelectionRemembered(this, ID_FORMAT_FONT_NAME))
	{
		ShowInBox(this, ID_FORMAT_FONT_NAME, GetFaceName(cfSelection));
		return;
	}

	// Show the name as it is listed, whatever the case that was typed
	ShowInBox(this, ID_FORMAT_FONT_NAME, pFont->m_strName);
	if ((cfSelection.dwMask & CFM_FACE) != 0 && pFont->m_strName.CompareNoCase(cfSelection.szFaceName) == 0)
	{
		return;
	}

	CHARFORMAT2 cf = {};
	cf.cbSize = sizeof(cf);
	cf.dwMask = CFM_FACE | CFM_CHARSET;
	cf.bCharSet = pFont->m_nCharSet;
	cf.bPitchAndFamily = pFont->m_nPitchAndFamily;
	_tcsncpy_s(cf.szFaceName, _countof(cf.szFaceName), pFont->m_strName, _TRUNCATE);
	SetCharFormat(cf);
	SetFocus();
#endif
}

void CIntelliNoteView::OnUpdateFormatFontName(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(TRUE);
#ifndef SHARED_HANDLERS
	SyncBox(this, ID_FORMAT_FONT_NAME, GetFaceName(GetCharFormatSelection()));
#endif
}

void CIntelliNoteView::OnFormatFontSize()
{
#ifndef SHARED_HANDLERS
	CMFCRibbonComboBox* pCombo = FindCombo(this, ID_FORMAT_FONT_SIZE);
	if (pCombo == nullptr || !IsBoxEdited(pCombo, ID_FORMAT_FONT_SIZE))
	{
		return;
	}

	CHARFORMAT2 cfSelection = {};
	GetRichEditCtrl().GetSelectionCharFormat(cfSelection);

	const LONG nHeight = ParseFontSize(pCombo->GetEditText());
	if (nHeight == 0 || !IsSelectionRemembered(this, ID_FORMAT_FONT_SIZE))
	{
		ShowInBox(this, ID_FORMAT_FONT_SIZE, GetSizeText(cfSelection));
		return;
	}

	// Show the size as it is applied, e.g. 10.5 for 10,49
	ShowInBox(this, ID_FORMAT_FONT_SIZE, FormatFontSize(nHeight));
	if ((cfSelection.dwMask & CFM_SIZE) != 0 && cfSelection.yHeight == nHeight)
	{
		return;
	}

	CHARFORMAT2 cf = {};
	cf.cbSize = sizeof(cf);
	cf.dwMask = CFM_SIZE;
	cf.yHeight = nHeight;
	SetCharFormat(cf);
	SetFocus();
#endif
}

void CIntelliNoteView::OnUpdateFormatFontSize(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(TRUE);
#ifndef SHARED_HANDLERS
	SyncBox(this, ID_FORMAT_FONT_SIZE, GetSizeText(GetCharFormatSelection()));
#endif
}

void CIntelliNoteView::OnFormatCharEffect(UINT nID)
{
	const DWORD dwEffect = GetCharEffect(nID);

	// The selection is read again because the cached format may be outdated
	CHARFORMAT2 cfSelection = {};
	GetRichEditCtrl().GetSelectionCharFormat(cfSelection);
	const bool bOn = (cfSelection.dwMask & dwEffect) != 0 && (cfSelection.dwEffects & dwEffect) != 0;

	CHARFORMAT2 cf = {};
	cf.cbSize = sizeof(cf);
	cf.dwMask = dwEffect;
	cf.dwEffects = bOn ? 0 : dwEffect;
	SetCharFormat(cf);
}

void CIntelliNoteView::OnUpdateFormatCharEffect(CCmdUI* pCmdUI)
{
	const DWORD dwEffect = GetCharEffect(pCmdUI->m_nID);
	const CHARFORMAT2& cf = GetCharFormatSelection();
	pCmdUI->Enable(TRUE);
	pCmdUI->SetCheck(((cf.dwMask & dwEffect) != 0 && (cf.dwEffects & dwEffect) != 0) ? 1 : 0);
}

void CIntelliNoteView::OnFormatColor(UINT nID)
{
#ifndef SHARED_HANDLERS
	COLORREF color = 0;
	if (!GetRibbonColor(this, nID, color))
	{
		return;
	}

	// The automatic color of the ribbon button is -1
	const bool bAutomatic = (color == static_cast<COLORREF>(-1));
	CHARFORMAT2 cf = {};
	cf.cbSize = sizeof(cf);
	if (nID == ID_CHAR_TEXT_COLOR)
	{
		cf.dwMask = CFM_COLOR;
		cf.dwEffects = bAutomatic ? CFE_AUTOCOLOR : 0;
		cf.crTextColor = bAutomatic ? 0 : color;
	}
	else
	{
		cf.dwMask = CFM_BACKCOLOR;
		cf.dwEffects = bAutomatic ? CFE_AUTOBACKCOLOR : 0;
		cf.crBackColor = bAutomatic ? 0 : color;
	}
	SetCharFormat(cf);
	SetFocus();
#else
	UNREFERENCED_PARAMETER(nID);
#endif
}

void CIntelliNoteView::OnUpdateFormatColor(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(TRUE);
}

void CIntelliNoteView::OnFormatParaAlign(UINT nID)
{
	PARAFORMAT2 pf = {};
	pf.cbSize = sizeof(pf);
	pf.dwMask = PFM_ALIGNMENT;
	pf.wAlignment = GetParaAlignment(nID);
	SetParaFormat(pf);
}

void CIntelliNoteView::OnUpdateFormatParaAlign(CCmdUI* pCmdUI)
{
	const PARAFORMAT2& pf = GetParaFormatSelection();
	pCmdUI->Enable(m_nWordWrap != WrapNone);
	pCmdUI->SetCheck(((pf.dwMask & PFM_ALIGNMENT) != 0 && pf.wAlignment == GetParaAlignment(pCmdUI->m_nID)) ? 1 : 0);
}

void CIntelliNoteView::OnFormatParaList(UINT nID)
{
	const WORD wType = GetListType(nID);

	// The selection is read again because the cached format may be outdated
	PARAFORMAT2 pfSelection = {};
	GetRichEditCtrl().GetParaFormat(pfSelection);
	const bool bOn = (pfSelection.dwMask & PFM_NUMBERING) != 0 && pfSelection.wNumbering == wType;

	PARAFORMAT2 pf = {};
	pf.cbSize = sizeof(pf);
	if (bOn)
	{
		pf.dwMask = PFM_NUMBERING | PFM_OFFSET;
		pf.wNumbering = 0;
		pf.dxOffset = 0;
	}
	else
	{
		pf.dwMask = PFM_NUMBERING;
		pf.wNumbering = wType;
		if (wType == PFN_ARABIC)
		{
			pf.dwMask |= PFM_NUMBERINGSTYLE | PFM_NUMBERINGSTART;
			pf.wNumberingStyle = PFNS_PERIOD;
			pf.wNumberingStart = 1;
		}

		// The marker needs room before the text of the item
		if ((pfSelection.dwMask & PFM_OFFSET) == 0 || pfSelection.dxOffset <= 0)
		{
			pf.dwMask |= PFM_OFFSET;
			pf.dxOffset = m_nBulletIndent;
		}
	}
	SetParaFormat(pf);
}

void CIntelliNoteView::OnUpdateFormatParaList(CCmdUI* pCmdUI)
{
	const PARAFORMAT2& pf = GetParaFormatSelection();
	pCmdUI->Enable(TRUE);
	pCmdUI->SetCheck(((pf.dwMask & PFM_NUMBERING) != 0 && pf.wNumbering == GetListType(pCmdUI->m_nID)) ? 1 : 0);
}

void CIntelliNoteView::OnFormatParaIndent(UINT nID)
{
	const LONG nStep = (nID == ID_PARA_INDENT_INCREASE) ? kIndentStep : -kIndentStep;

	// The selection is read again because the cached format may be outdated
	PARAFORMAT2 pfSelection = {};
	GetRichEditCtrl().GetParaFormat(pfSelection);

	PARAFORMAT2 pf = {};
	pf.cbSize = sizeof(pf);
	if (pfSelection.dwMask & PFM_STARTINDENT)
	{
		pf.dwMask = PFM_STARTINDENT;
		pf.dxStartIndent = std::clamp(pfSelection.dxStartIndent + nStep, 0L, kMaxIndent);
	}
	else
	{
		// The paragraphs have different indents, so each one of them is moved by the step.
		// PFM_OFFSETINDENT is relative only when it is used without PFM_STARTINDENT.
		pf.dwMask = PFM_OFFSETINDENT;
		pf.dxStartIndent = nStep;
	}
	SetParaFormat(pf);
}

void CIntelliNoteView::OnUpdateFormatParaIndent(CCmdUI* pCmdUI)
{
	const PARAFORMAT2& pf = GetParaFormatSelection();
	BOOL bEnable = TRUE;
	if (pf.dwMask & PFM_STARTINDENT)
	{
		bEnable = (pCmdUI->m_nID == ID_PARA_INDENT_INCREASE) ? (pf.dxStartIndent < kMaxIndent) : (pf.dxStartIndent > 0);
	}
	pCmdUI->Enable(bEnable);
}

// The status bar shows the caret position, the word count and the zoom level of the active view,
// and the View panel of the ribbon zooms it

namespace
{
	constexpr int kMinZoom = 10;
	constexpr int kMaxZoom = 500;
	constexpr int kZoomStep = 10;
	constexpr LONG kScanChunk = 4096; // characters read at once while the text is scanned
	constexpr TCHAR kObjectChar = static_cast<TCHAR>(0xFFFC); // stands for an embedded object in the text

	bool IsWordSeparator(TCHAR ch)
	{
		return _istspace(ch) != 0 || ch == kObjectChar;
	}

	// A paragraph mark or a line break
	bool IsLineBreak(TCHAR ch)
	{
		return ch == _T('\r') || ch == _T('\v');
	}

	// The text of a range without its hidden text, which holds the addresses of the hyperlinks
	bool GetVisibleText(ITextDocument* pDocument, LONG nFirst, LONG nLast, CString& strText)
	{
		ATL::CComPtr<ITextRange> pRange;
		if (pDocument == nullptr || FAILED(pDocument->Range(nFirst, nLast, &pRange)) || pRange == nullptr)
		{
			return false;
		}

		ATL::CComQIPtr<ITextRange2> pRange2(pRange);
		ATL::CComBSTR bstrText;
		if (pRange2 == nullptr || FAILED(pRange2->GetText2(tomNoHidden, &bstrText)))
		{
			return false;
		}

		strText.SetString(bstrText.m_str, bstrText.Length());
		return true;
	}

	// The number of characters between two positions that are shown
	int CountVisibleCharacters(ITextDocument* pDocument, LONG nFirst, LONG nLast)
	{
		CString strText;
		if (nLast > nFirst && GetVisibleText(pDocument, nFirst, nLast, strText))
		{
			return strText.GetLength();
		}
		return static_cast<int>(nLast - nFirst);
	}
}

bool CIntelliNoteView::GetCaretPosition(int& nLine, int& nColumn) const
{
	const CRichEditCtrl& ctrl = GetRichEditCtrl();
	if (ctrl.GetSafeHwnd() == nullptr)
	{
		return false;
	}

	CHARRANGE range = { 0, 0 };
	ctrl.GetSel(range);

	// The range is sorted, so the text object model tells which end of the selection is the caret
	long nFlags = 0;
	ATL::CComQIPtr<ITextDocument> pDocument(m_lpRichEditOle);
	ATL::CComPtr<ITextSelection> pSelection;
	if (pDocument != nullptr && SUCCEEDED(pDocument->GetSelection(&pSelection)) && pSelection != nullptr)
	{
		pSelection->GetFlags(&nFlags);
	}

	const LONG nCaret = (range.cpMin != range.cpMax && (nFlags & tomSelStartActive) != 0) ? range.cpMin : range.cpMax;

	ScanText();
	const auto itNext = std::upper_bound(m_arrLineStart.begin(), m_arrLineStart.end(), nCaret);
	if (itNext == m_arrLineStart.begin())
	{
		return false;
	}

	nLine = static_cast<int>(itNext - m_arrLineStart.begin());
	nColumn = CountVisibleCharacters(pDocument, *(itNext - 1), nCaret) + 1;
	return true;
}

int CIntelliNoteView::GetWordCount() const
{
	ScanText();
	return m_nWordCount;
}

void CIntelliNoteView::ScanText() const
{
	if (m_bTextScanned)
	{
		return;
	}

	m_nWordCount = 0;
	m_arrLineStart.assign(1, 0);

	const CRichEditCtrl& ctrl = GetRichEditCtrl();
	const LONG nLength = (ctrl.GetSafeHwnd() != nullptr) ? ctrl.GetTextLengthEx(GTL_NUMCHARS) : 0;
	ATL::CComQIPtr<ITextDocument> pDocument(m_lpRichEditOle);
	CString strChunk;
	CString strVisible;
	bool bInWord = false;
	for (LONG nFirst = 0; nFirst < nLength; )
	{
		const LONG nLast = (nLength - nFirst > kScanChunk) ? nFirst + kScanChunk : nLength;
		const int nCopied = ctrl.GetTextRange(nFirst, nLast, strChunk);
		if (nCopied <= 0)
		{
			break;
		}

		for (int nIndex = 0; nIndex < nCopied; nIndex++)
		{
			if (IsLineBreak(strChunk[nIndex]))
			{
				m_arrLineStart.push_back(nFirst + nIndex + 1);
			}
		}

		// The words are counted in the text that is shown, without the addresses of the hyperlinks
		const CString& strWords = GetVisibleText(pDocument, nFirst, nLast, strVisible) ? strVisible : strChunk;
		for (int nIndex = 0; nIndex < strWords.GetLength(); nIndex++)
		{
			const bool bWordChar = !IsWordSeparator(strWords[nIndex]);
			if (bWordChar && !bInWord)
			{
				m_nWordCount++;
			}
			bInWord = bWordChar;
		}
		nFirst = nLast;
	}

	m_bTextScanned = true;
}

int CIntelliNoteView::GetZoomPercent() const
{
	UINT nNumerator = 0;
	UINT nDenominator = 0;
	GetRichEditCtrl().SendMessage(EM_GETZOOM, reinterpret_cast<WPARAM>(&nNumerator), reinterpret_cast<LPARAM>(&nDenominator));

	// The control reports no ratio while it is not zoomed
	if (nNumerator == 0 || nDenominator == 0)
	{
		return 100;
	}
	return MulDiv(static_cast<int>(nNumerator), 100, static_cast<int>(nDenominator));
}

void CIntelliNoteView::SetZoomPercent(int nPercent)
{
	nPercent = std::clamp(nPercent, kMinZoom, kMaxZoom);
	if (nPercent == 100)
	{
		// Turning the zoom off shows the text at its normal size
		GetRichEditCtrl().SendMessage(EM_SETZOOM, 0, 0);
	}
	else
	{
		GetRichEditCtrl().SendMessage(EM_SETZOOM, static_cast<WPARAM>(nPercent), 100);
	}
}

BOOL CIntelliNoteView::OnTextChange()
{
	m_bTextScanned = false;

	// The parent window gets the notification as well
	return FALSE;
}

void CIntelliNoteView::OnViewZoom(UINT nID)
{
	// The zoom is read again because the control zooms by itself with the wheel of the mouse
	const int nZoom = GetZoomPercent();
	switch (nID)
	{
		case ID_VIEW_ZOOM_IN:
			SetZoomPercent((nZoom / kZoomStep + 1) * kZoomStep);
			break;
		case ID_VIEW_ZOOM_OUT:
			SetZoomPercent((nZoom - 1) / kZoomStep * kZoomStep);
			break;
		default:
			SetZoomPercent(100);
			break;
	}
}

void CIntelliNoteView::OnUpdateViewZoom(CCmdUI* pCmdUI)
{
	const int nZoom = GetZoomPercent();
	BOOL bEnable = TRUE;
	if (pCmdUI->m_nID == ID_VIEW_ZOOM_IN)
	{
		bEnable = (nZoom < kMaxZoom);
	}
	else if (pCmdUI->m_nID == ID_VIEW_ZOOM_OUT)
	{
		bEnable = (nZoom > kMinZoom);
	}
	pCmdUI->Enable(bEnable);
}
