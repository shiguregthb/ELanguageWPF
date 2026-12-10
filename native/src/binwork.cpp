// ELanguageWPF - zlib 压缩/解压 + 正则替换（全局命令）
//
// 输入输出都直接走指针（E 程序里本来就是大块内存），不经过 4KB 桥接文本，
// 所以 10-20MB 文本也能处理。真正的计算在托管侧（.NET）。
#include "elwp.h"

#include <string.h>

static char g_lastError[1024] = { 0 };
static INT  g_lastCount = 0;

// UTF-8 -> E 当前文本编码（UTF-8 模式下直接拷贝，GBK 模式下转换）
static void SetLastErrorText(const char* utf8)
{
    if (g_utf8Mode)
    {
        strncpy_s(g_lastError, sizeof(g_lastError), utf8 ? utf8 : "", _TRUNCATE);
        return;
    }

    g_lastError[0] = 0;
    if (utf8 == NULL || utf8[0] == 0)
        return;

    WCHAR w[512] = { 0 };
    if (MultiByteToWideChar(CP_UTF8, 0, utf8, -1, w, 512) <= 0)
        return;
    WideCharToMultiByte(936, 0, w, -1, g_lastError, sizeof(g_lastError), NULL, NULL);
}

// 字节集布局探测：易语言的字节集头有两种可能（不同版本/编译器差异）：
//   A：m_pBin -> [refcount][size][data]        （SDK CloneBinData 的做法）
//   B：m_pBin -> data，头在 data-8：[refcount][size][data]
// 这里两种都读一下，用 refcount==1 + 长度合理 来判断，避免解压全部失效。
static BOOL ProbeBin(PMDATA_INF a, INT n, INT i, const BYTE** data, INT* sizeOut, INT* refAOut, INT* lenAOut, INT* refBOut, INT* lenBOut)
{
    if (data) *data = NULL;
    if (sizeOut) *sizeOut = 0;
    if (refAOut) *refAOut = 0;
    if (lenAOut) *lenAOut = 0;
    if (refBOut) *refBOut = 0;
    if (lenBOut) *lenBOut = 0;
    if (a == NULL || n <= i || a[i].m_pBin == NULL)
        return FALSE;

    const BYTE* p = a[i].m_pBin;
    INT refA = 0, lenA = 0, refB = 0, lenB = 0;
    __try
    {
        refA = *(const INT*)p;
        lenA = *(const INT*)(p + sizeof(INT));
        refB = *(const INT*)(p - sizeof(INT) * 2);
        lenB = *(const INT*)(p - sizeof(INT));
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        refB = -1;
        lenB = -1;
    }

    const INT kMax = 512 * 1024 * 1024;
    BOOL okA = (refA == 1 && lenA > 0 && lenA <= kMax);
    BOOL okB = (refB == 1 && lenB > 0 && lenB <= kMax);

    if (refAOut) *refAOut = refA;
    if (lenAOut) *lenAOut = lenA;
    if (refBOut) *refBOut = refB;
    if (lenBOut) *lenBOut = lenB;

    if (okB && !okA)
    {
        if (data) *data = p;
        if (sizeOut) *sizeOut = lenB;
        return TRUE;
    }
    if (okA)
    {
        if (data) *data = p + sizeof(INT) * 2;
        if (sizeOut) *sizeOut = lenA;
        return TRUE;
    }
    if (lenA > 0 && lenA <= kMax)   // 兜底：按 A 解释
    {
        if (data) *data = p + sizeof(INT) * 2;
        if (sizeOut) *sizeOut = lenA;
        return TRUE;
    }
    return FALSE;
}

static const BYTE* BinData(PMDATA_INF a, INT n, INT i, INT* sizeOut)
{
    const BYTE* data = NULL;
    INT size = 0;
    if (!ProbeBin(a, n, i, &data, &size, NULL, NULL, NULL, NULL))
        return NULL;
    if (sizeOut) *sizeOut = size;
    return data;
}

static void SetBinResult(PMDATA_INF pRet, const void* data, INT size)
{
    pRet->m_dtDataType = SDT_BIN;
    pRet->m_pBin = NULL;
    if (data == NULL || size <= 0)
        return;

    BYTE* p = (BYTE*)SysAlloc(sizeof(INT) * 2 + (size_t)size);
    if (p == NULL)
        return;
    *(INT*)p = 1;
    *(INT*)(p + sizeof(INT)) = size;
    memcpy(p + sizeof(INT) * 2, data, (size_t)size);
    pRet->m_pBin = p;
}

static void SetTextResult(PMDATA_INF pRet, const char* data, INT size)
{
    pRet->m_dtDataType = SDT_TEXT;
    pRet->m_pText = NULL;
    if (size < 0)
        size = 0;

    char* p = (char*)SysAlloc((size_t)size + 1);
    if (p == NULL)
        return;
    if (data != NULL && size > 0)
        memcpy(p, data, (size_t)size);
    p[size] = 0;
    pRet->m_pText = p;
}

// 发一次同步工作请求，并把结果/错误转成 E 的返回值。
static void RunWork(PMDATA_INF pRet, BinWorkRequest* req, BOOL asBin)
{
    req->utf8 = g_utf8Mode ? 1 : 0;

    if (!BridgeWork(req))
    {
        SetLastErrorText("WPF 桥未就绪（设计期或初始化失败）");
        if (asBin) SetBinResult(pRet, NULL, 0);
        else SetTextResult(pRet, "", 0);
        return;
    }

    g_lastCount = req->count;
    if (req->result != 0)
    {
        SetLastErrorText(req->error[0] ? req->error : "处理失败");
        if (asBin) SetBinResult(pRet, NULL, 0);
        else SetTextResult(pRet, "", 0);
    }
    else
    {
        g_lastError[0] = 0;
        if (asBin)
            SetBinResult(pRet, (const void*)req->outPtr, req->outSize);
        else
            SetTextResult(pRet, (const char*)req->outPtr, req->outSize);
    }

    if (req->outPtr != 0)
        LocalFree((HLOCAL)req->outPtr);
    req->outPtr = 0;
}

extern "C" void __cdecl Cmd_ZlibCompress(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    INT size = 0;
    const BYTE* data = BinData(a, n, 1, &size);
    if (data == NULL)
    {
        SetLastErrorText("数据为空");
        SetBinResult(pRet, NULL, 0);
        return;
    }

    BinWorkRequest req;
    ZeroMemory(&req, sizeof(req));
    req.op = 1;
    req.inPtr = (UINT_PTR)data;
    req.inSize = size;
    RunWork(pRet, &req, TRUE);
}

extern "C" void __cdecl Cmd_ZlibUncompress(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    INT size = 0;
    const BYTE* data = BinData(a, n, 1, &size);
    if (data == NULL)
    {
        SetLastErrorText("数据为空");
        SetBinResult(pRet, NULL, 0);
        return;
    }

    BinWorkRequest req;
    ZeroMemory(&req, sizeof(req));
    req.op = 2;
    req.inPtr = (UINT_PTR)data;
    req.inSize = size;
    RunWork(pRet, &req, TRUE);
}

extern "C" void __cdecl Cmd_RegexReplace(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    const char* text = (n > 1 && a[1].m_pText != NULL) ? a[1].m_pText : NULL;
    const char* pattern = (n > 2 && a[2].m_pText != NULL) ? a[2].m_pText : NULL;
    const char* replacement = (n > 3 && a[3].m_pText != NULL) ? a[3].m_pText : "";

    if (text == NULL || pattern == NULL || pattern[0] == 0)
    {
        SetLastErrorText("文本或模式为空");
        SetTextResult(pRet, "", 0);
        return;
    }

    BinWorkRequest req;
    ZeroMemory(&req, sizeof(req));
    req.op = 3;
    req.inPtr = (UINT_PTR)text;
    req.inSize = (INT)strlen(text);
    req.patPtr = (UINT_PTR)pattern;
    req.patSize = (INT)strlen(pattern);
    req.repPtr = (UINT_PTR)replacement;
    req.repSize = (INT)strlen(replacement);
    RunWork(pRet, &req, FALSE);
}

extern "C" void __cdecl Cmd_LastError(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n; (void)a;
    SetTextResult(pRet, g_lastError, (INT)strlen(g_lastError));
}

extern "C" void __cdecl Cmd_LastMatchCount(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n; (void)a;
    pRet->m_int = g_lastCount;
    pRet->m_dtDataType = SDT_INT;
}

// 诊断：把 m_pBin 前后的原始内存 dump 出来，用于确定易语言字节集的真实布局。
extern "C" void __cdecl Cmd_DataHead(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    char out[1400];
    int pos = 0;
    out[0] = 0;

    if (a == NULL || n < 2)
    {
        SetTextResult(pRet, "noarg", 5);
        return;
    }

    const BYTE* p = a[1].m_pBin;
    pos += wsprintfA(out + pos, "type=%04X bin=%p pp=%p", (unsigned)a[1].m_dtDataType, (const void*)p, (const void*)a[1].m_ppBin);
    if (p == NULL)
    {
        SetTextResult(pRet, out, pos);
        return;
    }

    __try
    {
        const INT* d = (const INT*)(p - 16);
        pos += wsprintfA(out + pos, " | d[-16..0]=%08X,%08X,%08X,%08X,%08X",
                         (unsigned)d[0], (unsigned)d[1], (unsigned)d[2], (unsigned)d[3], (unsigned)d[4]);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        pos += wsprintfA(out + pos, " | pre-fault");
    }

    __try
    {
        pos += wsprintfA(out + pos, " | d[+4]=%08X", (unsigned)*(const INT*)(p + 4));
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        pos += wsprintfA(out + pos, " | post-fault");
    }

    __try
    {
        pos += wsprintfA(out + pos, " | h@p=");
        for (int i = 0; i < 8; i++)
            pos += wsprintfA(out + pos, "%02X ", p[i]);
        pos += wsprintfA(out + pos, "| h@p+8=");
        for (int i = 0; i < 8; i++)
            pos += wsprintfA(out + pos, "%02X ", p[8 + i]);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        pos += wsprintfA(out + pos, " | head-fault");
    }

    SetTextResult(pRet, out, pos);
}

// ---------------------------------------------------------------------------
// WPF_网页访问：模拟浏览器抓取（托管侧 HttpWebRequest）
static INT  g_lastHttpStatus = 0;
static char g_lastHttpError[1024] = { 0 };

static void SetHttpError(const char* utf8)
{
    if (g_utf8Mode)
    {
        strncpy_s(g_lastHttpError, sizeof(g_lastHttpError), utf8 ? utf8 : "", _TRUNCATE);
        return;
    }
    g_lastHttpError[0] = 0;
    if (utf8 == NULL || utf8[0] == 0)
        return;
    WCHAR w[512] = { 0 };
    if (MultiByteToWideChar(CP_UTF8, 0, utf8, -1, w, 512) <= 0)
        return;
    WideCharToMultiByte(936, 0, w, -1, g_lastHttpError, sizeof(g_lastHttpError), NULL, NULL);
}

extern "C" void __cdecl Cmd_WebFetch(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    const char* url = (n > 1 && a[1].m_pText != NULL) ? a[1].m_pText : NULL;
    const char* headers = (n > 2 && a[2].m_pText != NULL) ? a[2].m_pText : "";
    INT timeout = (n > 3 && a[3].m_int > 0) ? a[3].m_int : 0;

    g_lastHttpStatus = 0;
    g_lastHttpError[0] = 0;

    if (url == NULL || url[0] == 0)
    {
        SetHttpError("网址为空");
        SetBinResult(pRet, NULL, 0);
        return;
    }

    BinWorkRequest req;
    ZeroMemory(&req, sizeof(req));
    req.op = 4;
    req.utf8 = g_utf8Mode ? 1 : 0;
    req.inPtr = (UINT_PTR)url;
    req.inSize = (INT)strlen(url);
    req.patPtr = (UINT_PTR)headers;
    req.patSize = (INT)strlen(headers);
    req.timeoutMs = timeout;

    if (!BridgeWork(&req))
    {
        SetHttpError("WPF 桥未就绪（设计期或初始化失败）");
        SetBinResult(pRet, NULL, 0);
        return;
    }

    g_lastHttpStatus = req.count;
    if (req.result != 0)
    {
        SetHttpError(req.error[0] ? req.error : "访问失败");
        SetBinResult(pRet, NULL, 0);
    }
    else
    {
        SetBinResult(pRet, (const void*)req.outPtr, req.outSize);
    }

    if (req.outPtr != 0)
        LocalFree((HLOCAL)req.outPtr);
    req.outPtr = 0;
}

extern "C" void __cdecl Cmd_WebStatus(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n; (void)a;
    pRet->m_int = g_lastHttpStatus;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_WebError(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n; (void)a;
    SetTextResult(pRet, g_lastHttpError, (INT)strlen(g_lastHttpError));
}
