/*
    Copyright 2011-2018 Regshot Team
    Copyright 1999-2003,2007,2011 TiANWEi
    Copyright 2007 Belogorokhov Youri

    This file is part of Regshot.

    Regshot is free software: you can redistribute it and/or modify
    it under the terms of the GNU Lesser General Public License as published by
    the Free Software Foundation, either version 2.1 of the License, or
    (at your option) any later version.

    Regshot is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU Lesser General Public License for more details.

    You should have received a copy of the GNU Lesser General Public License
    along with Regshot.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "common.h"

// Some strings used to write to HTML or TEXT file
LPTSTR lpszCRLF = TEXT("\r\n");  // {0x0d,0x0a,0x00};
LPTSTR lpszTextLine = TEXT("\r\n----------------------------------\r\n");
LPTSTR lpszHTML_BR = TEXT("<BR>\r\n");
LPTSTR lpszHTMLBegin = TEXT("<HTML>\r\n");
LPTSTR lpszHTMLEnd = TEXT("</HTML>\r\n");
LPTSTR lpszHTMLHeadBegin = TEXT("<HEAD>\r\n");
LPTSTR lpszHTML_CType =
#ifdef _UNICODE
TEXT("<meta http-equiv=\"Content-Type\" content=\"text/html; charset=utf-16\">\r\n");
#else
TEXT("<meta http-equiv=\"Content-Type\" content=\"text/html; charset=ISO-8859-1\">\r\n");
#endif
LPTSTR lpszHTMLHeadEnd = TEXT("</HEAD>\r\n");
LPTSTR lpszHTMLTd1Begin = TEXT("<TR><TD BGCOLOR=\"#669999\" ALIGN=\"LEFT\"><FONT COLOR=\"WHITE\"><B>");
LPTSTR lpszHTMLTd1End = TEXT("</B></FONT></TD></TR>\r\n");
LPTSTR lpszHTMLTd2Begin = TEXT("<TR><TD NOWRAP><FONT COLOR=\"BLACK\">");
LPTSTR lpszHTMLTd2End = TEXT("</FONT></TD></TR>\r\n");
// color idea got from HANDLE(Youri) at wgapatcher.ru :) 1.8
LPTSTR lpszHTML_CSS = TEXT("<STYLE TYPE = \"text/css\">td{font-family:\"Tahoma\";font-size:9pt}\
tr{font-size:9pt}body{font-size:9pt}\
.a{background:#FFFFFF}.b{background:#E0F0E0}</STYLE>\r\n");  // 1.8.2 from e0e0e0 to e0f0e0 by Charles
LPTSTR lpszHTMLBodyBegin = TEXT("<BODY BGCOLOR=\"#FFFFFF\" TEXT=\"#000000\" LINK=\"#C8C8C8\">\r\n");
LPTSTR lpszHTMLBodyEnd = TEXT("</BODY>\r\n");
LPTSTR lpszHTMLTableBegin = TEXT("<TABLE BORDER=\"0\" WIDTH=\"480\">\r\n");
LPTSTR lpszHTMLTableEnd = TEXT("</TABLE>\r\n");
LPTSTR lpszHTMLSpan1 = TEXT("<SPAN CLASS=\"a\">");
LPTSTR lpszHTMLSpan2 = TEXT("<SPAN CLASS=\"b\">");
LPTSTR lpszHTMLSpanEnd = TEXT("</SPAN>");
LPTSTR lpszHTMLWebSiteBegin = TEXT("<FONT COLOR=\"#888888\">Created with <A HREF=\"http://sourceforge.net/projects/regshot/\">");
LPTSTR lpszHTMLWebSiteEnd = TEXT("</A></FONT><BR>\r\n");

HANDLE hFile;  // Handle of file regshot use


// ----------------------------------------------------------------------
// Several routines to write to an output file
// ----------------------------------------------------------------------

// ----------------------------------------------------------------------
VOID WriteTStrAsUTF8(LPCTSTR lpsz)
{
    if (NULL == lpsz) return;

#ifdef _UNICODE
    // convert whole NUL-terminated wide string to UTF-8 and write (omit terminating NUL)
    int required = WideCharToMultiByte(CP_UTF8, 0, lpsz, -1, NULL, 0, NULL, NULL);
    if (required > 1) {
        char* buf = (char*)malloc((size_t)required);
        if (buf) {
            WideCharToMultiByte(CP_UTF8, 0, lpsz, -1, buf, required, NULL, NULL);
            // write bytes without terminating NUL
            WriteFile(hFile, buf, (DWORD)(required - 1), &NBW, NULL);
            free(buf);
        }
    }
    // ANSI build: write raw bytes
#else
    WriteFile(hFile, lpsz, (DWORD)strlen(lpsz), &NBW, NULL);
#endif
}

VOID WriteTStrCountAsUTF8(LPCTSTR lpsz, size_t nChars)
{
    if (NULL == lpsz || 0 == nChars) return;

#ifdef _UNICODE
    // Convert exactly nChars wide characters (no terminating NUL) to UTF-8
    int required = WideCharToMultiByte(CP_UTF8, 0, lpsz, (int)nChars, NULL, 0, NULL, NULL);
    if (required > 0) {
        char* buf = (char*)malloc((size_t)required);
        if (buf) {
            WideCharToMultiByte(CP_UTF8, 0, lpsz, (int)nChars, buf, required, NULL, NULL);
            WriteFile(hFile, buf, (DWORD)required, &NBW, NULL);
            free(buf);
        }
    }
#else
    // ANSI build: each TCHAR is a single byte
    WriteFile(hFile, lpsz, (DWORD)nChars, &NBW, NULL);
#endif
}

typedef struct _JSONWRITER {
    HANDLE hOutput;
    BOOL fSuccess;
} JSONWRITER;

static VOID WriteJSONBytes(JSONWRITER* lpWriter, const char* text, DWORD length)
{
    DWORD written;

    if (lpWriter->fSuccess && length != 0 &&
        (!WriteFile(lpWriter->hOutput, text, length, &written, NULL) || written != length)) {
        lpWriter->fSuccess = FALSE;
    }
}

static VOID WriteJSONLiteral(JSONWRITER* lpWriter, const char* text)
{
    WriteJSONBytes(lpWriter, text, (DWORD)strlen(text));
}

static VOID WriteJSONString(JSONWRITER* lpWriter, LPCTSTR text)
{
    const WCHAR* wideText;
    WCHAR* allocatedWide = NULL;
    char* utf8;
    int length;
    size_t i, start;

    if (NULL == text) {
        WriteJSONLiteral(lpWriter, "null");
        return;
    }
#ifdef _UNICODE
    wideText = text;
#else
    length = MultiByteToWideChar(CP_ACP, 0, text, -1, NULL, 0);
    if (length == 0 || NULL == (allocatedWide = MYALLOC(length * sizeof(WCHAR))) ||
        0 == MultiByteToWideChar(CP_ACP, 0, text, -1, allocatedWide, length)) {
        if (NULL != allocatedWide) MYFREE(allocatedWide);
        lpWriter->fSuccess = FALSE;
        return;
    }
    wideText = allocatedWide;
#endif
    length = WideCharToMultiByte(CP_UTF8, 0, wideText, -1, NULL, 0, NULL, NULL);
    utf8 = length > 0 ? MYALLOC(length) : NULL;
    if (NULL == utf8 || 0 == WideCharToMultiByte(CP_UTF8, 0, wideText, -1, utf8, length, NULL, NULL)) {
        if (NULL != utf8) MYFREE(utf8);
        if (NULL != allocatedWide) MYFREE(allocatedWide);
        lpWriter->fSuccess = FALSE;
        return;
    }
    if (NULL != allocatedWide) MYFREE(allocatedWide);

    WriteJSONLiteral(lpWriter, "\"");
    start = 0;
    for (i = 0; i < (size_t)length - 1; i++) {
        unsigned char ch = (unsigned char)utf8[i];
        if (ch < 0x20 || ch == '"' || ch == '\\') {
            char escape[7];
            WriteJSONBytes(lpWriter, utf8 + start, (DWORD)(i - start));
            if (ch == '"' || ch == '\\') {
                escape[0] = '\\';
                escape[1] = (char)ch;
                WriteJSONBytes(lpWriter, escape, 2);
            }
            else {
                sprintf_s(escape, sizeof(escape), "\\u%04x", (unsigned int)ch);
                WriteJSONBytes(lpWriter, escape, 6);
            }
            start = i + 1;
        }
    }
    WriteJSONBytes(lpWriter, utf8 + start, (DWORD)(i - start));
    WriteJSONLiteral(lpWriter, "\"");
    MYFREE(utf8);
}

static VOID WriteJSONShot(JSONWRITER* lpWriter, LPREGSHOT lpShot)
{
    TCHAR dateTime[32];

    _sntprintf_s(dateTime, _countof(dateTime), _TRUNCATE, TEXT("%04d-%02d-%02d %02d:%02d:%02d"),
        lpShot->systemtime.wYear, lpShot->systemtime.wMonth, lpShot->systemtime.wDay,
        lpShot->systemtime.wHour, lpShot->systemtime.wMinute, lpShot->systemtime.wSecond);
    WriteJSONLiteral(lpWriter, "{\"date_time\":");
    WriteJSONString(lpWriter, dateTime);
    WriteJSONLiteral(lpWriter, ",\"computer\":");
    WriteJSONString(lpWriter, lpShot->lpszComputerName);
    WriteJSONLiteral(lpWriter, ",\"username\":");
    WriteJSONString(lpWriter, lpShot->lpszUserName);
    WriteJSONLiteral(lpWriter, "}");
}

static VOID WriteJSONPart(JSONWRITER* lpWriter, const char* name, DWORD count, DWORD action, LPCOMPRESULT lpCR)
{
    char number[32];
    BOOL firstEntry = TRUE;

    sprintf_s(number, sizeof(number), "%lu", (unsigned long)count);
    WriteJSONLiteral(lpWriter, "\"");
    WriteJSONLiteral(lpWriter, name);
    WriteJSONLiteral(lpWriter, "\":{\"count\":");
    WriteJSONLiteral(lpWriter, number);
    WriteJSONLiteral(lpWriter, ",\"entries\":[");
    for (; NULL != lpCR; lpCR = lpCR->lpNextCR) {
        LPTSTR strings[MAX_RESULT_STRINGS];
        size_t countStrings = 0, i;
        BOOL firstString = TRUE;

        if (NULL != lpCR->lpContentOld) {
            countStrings = ResultToString(strings, countStrings, action, lpCR->lpContentOld, FALSE);
        }
        if (NULL != lpCR->lpContentNew) {
            countStrings = ResultToString(strings, countStrings, action, lpCR->lpContentNew, TRUE);
        }
        if (!firstEntry) WriteJSONLiteral(lpWriter, ",");
        firstEntry = FALSE;
        WriteJSONLiteral(lpWriter, "{\"lines\":[");
        for (i = 0; i < countStrings; i++) {
            if (NULL == strings[i]) continue;
            if (!firstString) WriteJSONLiteral(lpWriter, ",");
            firstString = FALSE;
            WriteJSONString(lpWriter, strings[i]);
            MYFREE(strings[i]);
        }
        WriteJSONLiteral(lpWriter, "]}");
    }
    WriteJSONLiteral(lpWriter, "]}");
}

BOOL WriteJSONReport(LPCTSTR lpszFileName, LPCTSTR lpszComment)
{
    JSONWRITER writer;
    char total[32];
    BOOL closeSuccess;

    writer.hOutput = CreateFile(lpszFileName, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (INVALID_HANDLE_VALUE == writer.hOutput) return FALSE;
    writer.fSuccess = TRUE;
    WriteJSONLiteral(&writer, "{\"comment\":");
    WriteJSONString(&writer, lpszComment);
    WriteJSONLiteral(&writer, ",\"shots\":[");
    WriteJSONShot(&writer, CompareResult.lpShot1);
    WriteJSONLiteral(&writer, ",");
    WriteJSONShot(&writer, CompareResult.lpShot2);
    sprintf_s(total, sizeof(total), "%lu", (unsigned long)CompareResult.stcChanged.cAll);
    WriteJSONLiteral(&writer, "],\"total_changes\":");
    WriteJSONLiteral(&writer, total);
    WriteJSONLiteral(&writer, ",\"changes\":{");
    WriteJSONPart(&writer, "keys_deleted", CompareResult.stcDeleted.cKeys, KEYDEL, CompareResult.stCRHeads.lpCRKeyDeleted);
    WriteJSONLiteral(&writer, ",");
    WriteJSONPart(&writer, "keys_added", CompareResult.stcAdded.cKeys, KEYADD, CompareResult.stCRHeads.lpCRKeyAdded);
    WriteJSONLiteral(&writer, ",");
    WriteJSONPart(&writer, "values_deleted", CompareResult.stcDeleted.cValues, VALDEL, CompareResult.stCRHeads.lpCRValDeleted);
    WriteJSONLiteral(&writer, ",");
    WriteJSONPart(&writer, "values_added", CompareResult.stcAdded.cValues, VALADD, CompareResult.stCRHeads.lpCRValAdded);
    WriteJSONLiteral(&writer, ",");
    WriteJSONPart(&writer, "values_modified", CompareResult.stcModified.cValues, VALMODI, CompareResult.stCRHeads.lpCRValModified);
    WriteJSONLiteral(&writer, ",");
    WriteJSONPart(&writer, "directories_deleted", CompareResult.stcDeleted.cDirs, DIRDEL, CompareResult.stCRHeads.lpCRDirDeleted);
    WriteJSONLiteral(&writer, ",");
    WriteJSONPart(&writer, "directories_added", CompareResult.stcAdded.cDirs, DIRADD, CompareResult.stCRHeads.lpCRDirAdded);
    WriteJSONLiteral(&writer, ",");
    WriteJSONPart(&writer, "directories_modified", CompareResult.stcModified.cDirs, DIRMODI, CompareResult.stCRHeads.lpCRDirModified);
    WriteJSONLiteral(&writer, ",");
    WriteJSONPart(&writer, "files_deleted", CompareResult.stcDeleted.cFiles, FILEDEL, CompareResult.stCRHeads.lpCRFileDeleted);
    WriteJSONLiteral(&writer, ",");
    WriteJSONPart(&writer, "files_added", CompareResult.stcAdded.cFiles, FILEADD, CompareResult.stCRHeads.lpCRFileAdded);
    WriteJSONLiteral(&writer, ",");
    WriteJSONPart(&writer, "files_modified", CompareResult.stcModified.cFiles, FILEMODI, CompareResult.stCRHeads.lpCRFileModified);
    WriteJSONLiteral(&writer, "}}\r\n");
    closeSuccess = CloseHandle(writer.hOutput);
    if (!writer.fSuccess || !closeSuccess) {
        DeleteFile(lpszFileName);
        return FALSE;
    }
    return TRUE;
}

VOID WriteTableHead(LPTSTR lpszText, DWORD nCount, BOOL fAsHTML)
{
    TCHAR szCount[17];

    _sntprintf_s(szCount, 17, 17, TEXT("%u\0"), nCount);
    szCount[16] = (TCHAR)'\0';  // saftey NULL char

    if (fAsHTML) {
        WriteFile(hFile, lpszHTML_BR, (DWORD)(_tcslen(lpszHTML_BR) * sizeof(TCHAR)), &NBW, NULL);
        WriteFile(hFile, lpszHTMLTableBegin, (DWORD)(_tcslen(lpszHTMLTableBegin) * sizeof(TCHAR)), &NBW, NULL);
        WriteFile(hFile, lpszHTMLTd1Begin, (DWORD)(_tcslen(lpszHTMLTd1Begin) * sizeof(TCHAR)), &NBW, NULL);
    }
    else {
        WriteTStrAsUTF8(lpszTextLine);
    }

    if (fAsHTML) {
        WriteFile(hFile, lpszText, (DWORD)(_tcslen(lpszText) * sizeof(TCHAR)), &NBW, NULL);
        WriteFile(hFile, TEXT(" "), (DWORD)(1 * sizeof(TCHAR)), &NBW, NULL);
        WriteFile(hFile, szCount, (DWORD)(_tcslen(szCount) * sizeof(TCHAR)), &NBW, NULL);
    }
    else {
        WriteTStrAsUTF8(lpszText);
        WriteTStrAsUTF8(TEXT(" "));
        WriteTStrAsUTF8(szCount);
    }

    if (fAsHTML) {
        WriteFile(hFile, lpszHTMLTd1End, (DWORD)(_tcslen(lpszHTMLTd1End) * sizeof(TCHAR)), &NBW, NULL);
        WriteFile(hFile, lpszHTMLTableEnd, (DWORD)(_tcslen(lpszHTMLTableEnd) * sizeof(TCHAR)), &NBW, NULL);
    }
    else {
        WriteTStrAsUTF8(lpszTextLine);
    }
}

// ----------------------------------------------------------------------
VOID WritePart(DWORD nActionType, LPCOMPRESULT lpStartCR, BOOL fAsHTML, BOOL fUseColor)
{
    size_t nCharsToWrite;
    size_t nCharsToGo;
    LPTSTR lpszResultTemp;
    LPCOMPRESULT lpCR;
    BOOL fColor;  // color flip-flop flag
    DWORD cbHTMLSpan1;
    DWORD cbHTMLSpan2;
    DWORD cbHTMLSpanEnd;
    DWORD cbHTML_BR;
    size_t i;
    LPTSTR rgszResultStrings[MAX_RESULT_STRINGS];
    size_t iResultStringsMac;

    cbHTMLSpan1 = 0;
    cbHTMLSpan2 = 0;
    cbHTMLSpanEnd = 0;
    cbHTML_BR = 0;

    if (fAsHTML) {
        WriteFile(hFile, lpszHTMLTableBegin, (DWORD)(_tcslen(lpszHTMLTableBegin) * sizeof(TCHAR)), &NBW, NULL);
        WriteFile(hFile, lpszHTMLTd2Begin, (DWORD)(_tcslen(lpszHTMLTd2Begin) * sizeof(TCHAR)), &NBW, NULL);
        if (fUseColor) {
            cbHTMLSpan1 = (DWORD)(_tcslen(lpszHTMLSpan1) * sizeof(TCHAR));
            cbHTMLSpan2 = (DWORD)(_tcslen(lpszHTMLSpan2) * sizeof(TCHAR));
            cbHTMLSpanEnd = (DWORD)(_tcslen(lpszHTMLSpanEnd) * sizeof(TCHAR));
        }
        cbHTML_BR = (DWORD)(_tcslen(lpszHTML_BR) * sizeof(TCHAR));
    }

    fColor = FALSE;
    for (lpCR = lpStartCR; NULL != lpCR; lpCR = lpCR->lpNextCR) {
        iResultStringsMac = 0;

        if (NULL != lpCR->lpContentOld) {
            iResultStringsMac = ResultToString(rgszResultStrings, iResultStringsMac, nActionType, lpCR->lpContentOld, FALSE);
        }
        if (NULL != lpCR->lpContentNew) {
            iResultStringsMac = ResultToString(rgszResultStrings, iResultStringsMac, nActionType, lpCR->lpContentNew, TRUE);
        }

        for (i = 0; i < iResultStringsMac; i++) {
            if (NULL == rgszResultStrings[i]) {
                continue;
            }

            if (fAsHTML) {
                // 1.8.0: zebra/flip-flop colors
                if (fUseColor) {
                    if (!fColor) {
                        WriteFile(hFile, lpszHTMLSpan1, cbHTMLSpan1, &NBW, NULL);
                    }
                    else {
                        WriteFile(hFile, lpszHTMLSpan2, cbHTMLSpan2, &NBW, NULL);
                    }
                }
            }

            lpszResultTemp = rgszResultStrings[i];
            for (nCharsToGo = _tcslen(rgszResultStrings[i]); 0 < nCharsToGo;) {
                nCharsToWrite = nCharsToGo;
                if (HTMLWRAPLENGTH < nCharsToWrite) {
                    nCharsToWrite = HTMLWRAPLENGTH;
#ifdef _UNICODE
                    if (!fAsHTML && lpszResultTemp[nCharsToWrite - 1] >= 0xD800 && lpszResultTemp[nCharsToWrite - 1] <= 0xDBFF &&
                        lpszResultTemp[nCharsToWrite] >= 0xDC00 && lpszResultTemp[nCharsToWrite] <= 0xDFFF) {
                        nCharsToWrite--;
                    }
#endif
                }

                if (fAsHTML) {
                    WriteFile(hFile, lpszResultTemp, (DWORD)(nCharsToWrite * sizeof(TCHAR)), &NBW, NULL);
                }
                else {
                    WriteTStrCountAsUTF8(lpszResultTemp, nCharsToWrite);
                }
                lpszResultTemp += nCharsToWrite;
                nCharsToGo -= nCharsToWrite;

                if (0 == nCharsToGo) {
                    break;  // skip newline
                }

                if (fAsHTML) {
                    WriteFile(hFile, lpszHTML_BR, cbHTML_BR, &NBW, NULL);
                }
                else {
                    WriteTStrAsUTF8(lpszCRLF);
                }
            }
            MYFREE(rgszResultStrings[i]);

            if (fAsHTML) {
                if (fUseColor) {
                    WriteFile(hFile, lpszHTMLSpanEnd, cbHTMLSpanEnd, &NBW, NULL);
                }
                WriteFile(hFile, lpszHTML_BR, cbHTML_BR, &NBW, NULL);
            }
            else {
                WriteTStrAsUTF8(lpszCRLF);
            }
        }

        // since 1.9.1: Separate objects in output with empty line
        if (fOutSeparateObjs) {
            if (fAsHTML) {
                WriteFile(hFile, lpszHTML_BR, cbHTML_BR, &NBW, NULL);
            }
            else {
                WriteTStrAsUTF8(lpszCRLF);
            }
        }

        // 1.8.0: zebra/flip-flop colors
        if (fUseColor) {
            fColor = !fColor;
        }

        // Increase count
        cCurrent++;

        // Update progress bar display
        if (0 != cEnd) {
            nCurrentTime = GetTickCount();
            if (REFRESHINTERVAL < (nCurrentTime - nLastTime)) {
                UI_UpdateProgressBar();
            }
        }
    }

    if (fAsHTML) {
        WriteFile(hFile, lpszHTMLTd2End, (DWORD)(_tcslen(lpszHTMLTd2End) * sizeof(TCHAR)), &NBW, NULL);
        WriteFile(hFile, lpszHTMLTableEnd, (DWORD)(_tcslen(lpszHTMLTableEnd) * sizeof(TCHAR)), &NBW, NULL);
    }
}

// ----------------------------------------------------------------------
VOID WriteTitle(LPTSTR lpszTitle, LPTSTR lpszValue, BOOL fAsHTML)
{
    if (fAsHTML) {
        WriteFile(hFile, lpszHTMLTableBegin, (DWORD)(_tcslen(lpszHTMLTableBegin) * sizeof(TCHAR)), &NBW, NULL);
        WriteFile(hFile, lpszHTMLTd1Begin, (DWORD)(_tcslen(lpszHTMLTd1Begin) * sizeof(TCHAR)), &NBW, NULL);
    }

    if (fAsHTML) {
        WriteFile(hFile, lpszTitle, (DWORD)(_tcslen(lpszTitle) * sizeof(TCHAR)), &NBW, NULL);
        WriteFile(hFile, TEXT(" "), (DWORD)(_tcslen(TEXT(" ")) * sizeof(TCHAR)), &NBW, NULL);
        WriteFile(hFile, lpszValue, (DWORD)(_tcslen(lpszValue) * sizeof(TCHAR)), &NBW, NULL);
    }
    else {
        // write title and value as UTF-8/ANSI for text output
        WriteTStrAsUTF8(lpszTitle);
        {
            const char sp = ' ';
            WriteFile(hFile, &sp, 1, &NBW, NULL);
        }
        WriteTStrAsUTF8(lpszValue);
    }

    if (fAsHTML) {
        WriteFile(hFile, lpszHTMLTd1End, (DWORD)(_tcslen(lpszHTMLTd1End) * sizeof(TCHAR)), &NBW, NULL);
        WriteFile(hFile, lpszHTMLTableEnd, (DWORD)(_tcslen(lpszHTMLTableEnd) * sizeof(TCHAR)), &NBW, NULL);
    }
    else {
        WriteTStrAsUTF8(lpszCRLF);
    }
}

// ----------------------------------------------------------------------
VOID WriteHTMLBegin(void)
{
    WriteFile(hFile, lpszHTMLBegin, (DWORD)(_tcslen(lpszHTMLBegin) * sizeof(TCHAR)), &NBW, NULL);
    WriteFile(hFile, lpszHTMLHeadBegin, (DWORD)(_tcslen(lpszHTMLHeadBegin) * sizeof(TCHAR)), &NBW, NULL);
    WriteFile(hFile, lpszHTML_CType, (DWORD)(_tcslen(lpszHTML_CType) * sizeof(TCHAR)), &NBW, NULL);
    WriteFile(hFile, lpszHTML_CSS, (DWORD)(_tcslen(lpszHTML_CSS) * sizeof(TCHAR)), &NBW, NULL);
    WriteFile(hFile, lpszHTMLHeadEnd, (DWORD)(_tcslen(lpszHTMLHeadEnd) * sizeof(TCHAR)), &NBW, NULL);
    WriteFile(hFile, lpszHTMLBodyBegin, (DWORD)(_tcslen(lpszHTMLBodyBegin) * sizeof(TCHAR)), &NBW, NULL);

    WriteFile(hFile, lpszHTMLWebSiteBegin, (DWORD)(_tcslen(lpszHTMLWebSiteBegin) * sizeof(TCHAR)), &NBW, NULL);
    WriteFile(hFile, lpszProgramName, (DWORD)(_tcslen(lpszProgramName) * sizeof(TCHAR)), &NBW, NULL);
    WriteFile(hFile, lpszHTMLWebSiteEnd, (DWORD)(_tcslen(lpszHTMLWebSiteEnd) * sizeof(TCHAR)), &NBW, NULL);
}

// ----------------------------------------------------------------------
VOID WriteHTMLEnd(void)
{
    WriteFile(hFile, lpszHTMLBodyEnd, (DWORD)(_tcslen(lpszHTMLBodyEnd) * sizeof(TCHAR)), &NBW, NULL);
    WriteFile(hFile, lpszHTMLEnd, (DWORD)(_tcslen(lpszHTMLEnd) * sizeof(TCHAR)), &NBW, NULL);
}

// ----------------------------------------------------------------------
VOID WriteHTML_BR(void)
{
    WriteFile(hFile, lpszHTML_BR, (DWORD)(_tcslen(lpszHTML_BR) * sizeof(TCHAR)), &NBW, NULL);
}