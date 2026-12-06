/* app_strings.cpp - included by app_main.cpp. Not compiled on its own. */

static b32
AreEqual(buffer A, buffer B)
{
    b32 Result = false;

    if(A.Count == B.Count)
    {
        Result = true;
        for(size_t Index = 0; Index < A.Count; ++Index)
        {
            if(A.Data[Index] != B.Data[Index])
            {
                Result = false;
                break;
            }
        }
    }

    return Result;
}

/* NOTE: Returns the part of Source before the first Delimiter and advances Source past it.
   When the delimiter is absent, the whole remainder is returned and Source becomes empty.
   The result aliases Source; nothing is allocated. */
static buffer
NextToken(buffer *Source, u8 Delimiter)
{
    buffer Result = {};

    size_t Index = 0;
    while((Index < Source->Count) && (Source->Data[Index] != Delimiter))
    {
        ++Index;
    }

    Result.Data = Source->Data;
    Result.Count = Index;

    size_t Skip = (Index < Source->Count) ? (Index + 1) : Index;
    Source->Data += Skip;
    Source->Count -= Skip;

    return Result;
}
