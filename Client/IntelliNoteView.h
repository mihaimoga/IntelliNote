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

// IntelliNoteView.h : interface of the CIntelliNoteView class
//

#pragma once

#include <vector>

class CIntelliNoteCntrItem;

class CIntelliNoteView : public CRichEditView
{
protected: // create from serialization only
	CIntelliNoteView() noexcept;
	DECLARE_DYNCREATE(CIntelliNoteView)

// Attributes
public:
	CIntelliNoteDoc* GetDocument() const;
	// The line and the column of the caret, both starting from 1. A line ends with a paragraph mark or a line break,
	// so the position does not depend on how the text wraps. The hidden text, such as the addresses of the hyperlinks,
	// is not counted in the column.
	bool GetCaretPosition(int& nLine, int& nColumn) const;
	// The words of the text that is shown
	int GetWordCount() const;
	int GetZoomPercent() const;

// Operations
public:

// Overrides
public:
	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
protected:
	virtual void OnInitialUpdate(); // called first time after construct
	virtual BOOL OnPreparePrinting(CPrintInfo* pInfo);

// Implementation
public:
	virtual ~CIntelliNoteView();
#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

protected:
	void SetZoomPercent(int nPercent);

private:
	void ScanText() const;

	// The text is scanned again only after it changed
	mutable bool m_bTextScanned = false;
	mutable int m_nWordCount = 0;
	mutable std::vector<LONG> m_arrLineStart; // the position where each line of the text starts

// Generated message map functions
protected:
	afx_msg void OnDestroy();
	afx_msg void OnFilePrintPreview();
	afx_msg void OnRButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
	afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
	afx_msg void OnDateTime();
	afx_msg void OnUndo();
	afx_msg void OnUpdateUndo(CCmdUI *pCmdUI);
	afx_msg void OnRedo();
	afx_msg void OnUpdateRedo(CCmdUI *pCmdUI);
	afx_msg void OnFormatFontName();
	afx_msg void OnUpdateFormatFontName(CCmdUI* pCmdUI);
	afx_msg void OnFormatFontSize();
	afx_msg void OnUpdateFormatFontSize(CCmdUI* pCmdUI);
	afx_msg void OnFormatCharEffect(UINT nID);
	afx_msg void OnUpdateFormatCharEffect(CCmdUI* pCmdUI);
	afx_msg void OnFormatColor(UINT nID);
	afx_msg void OnUpdateFormatColor(CCmdUI* pCmdUI);
	afx_msg void OnFormatParaAlign(UINT nID);
	afx_msg void OnUpdateFormatParaAlign(CCmdUI* pCmdUI);
	afx_msg void OnFormatParaList(UINT nID);
	afx_msg void OnUpdateFormatParaList(CCmdUI* pCmdUI);
	afx_msg void OnFormatParaIndent(UINT nID);
	afx_msg void OnUpdateFormatParaIndent(CCmdUI* pCmdUI);
	afx_msg BOOL OnTextChange();
	afx_msg void OnViewZoom(UINT nID);
	afx_msg void OnUpdateViewZoom(CCmdUI* pCmdUI);

	DECLARE_MESSAGE_MAP()
};

#ifndef _DEBUG  // debug version in IntelliNoteView.cpp
inline CIntelliNoteDoc* CIntelliNoteView::GetDocument() const
   { return reinterpret_cast<CIntelliNoteDoc*>(m_pDocument); }
#endif
