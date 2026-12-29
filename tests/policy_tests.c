#include "../src/policy.h"
#include <stdio.h>
#include <stdlib.h>
#define CHECK(x) do { if (!(x)) {fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;} } while(0)
int main(void) {
    static KS_ADAPT a;
    wchar_t buf[512],again[512],tag[24];
    char response[9000];
    CHECK(ks_technical(L"API") && ks_technical(L"sql") && ks_technical(L"fooBar"));
    CHECK(ks_technical(L"v5") && ks_technical(L"foo_bar") && !ks_technical(L"sghl"));
    CHECK(ks_feedback(&a,L"one.exe",L"col",-12)==-12);
    CHECK(ks_feedback(&a,L"two.exe",L"col",0)==0);
    CHECK(ks_feedback(&a,L"one.exe",L"col",-18)==-30);
    CHECK(ks_feedback(&a,L"one.exe",L"col",6)==-24);
    CHECK(ks_feedback(&a,L"one.exe",L"two words",6)==0);
    CHECK(ks_fa_edit(L"میروم نمیخواهم کتاب ها برنامه نویسی نرم افزار خانه ی من سلام،خوبی؟",buf,512)==1);
    CHECK(!wcscmp(buf,L"می‌روم نمی‌خواهم کتاب‌ها برنامه‌نویسی نرم‌افزار خانه‌ی من سلام، خوبی؟"));
    CHECK(ks_fa_edit(buf,again,512)==0);
    CHECK(ks_fa_edit(L"مینویسیم نمی خوانند کتاب هایشان بزرگ ترین",buf,512)==1);
    CHECK(!wcscmp(buf,L"می‌نویسیم نمی‌خوانند کتاب‌هایشان بزرگ‌ترین"));
    CHECK(!ks_fa_edit(L"می‌نویسیم https://site/میروم/abc",buf,512));
    CHECK(ks_fa_edit(L"میوه میخک تهران 123",buf,512)==0);
    CHECK(ks_fa_edit(L"میروم",buf,3)==-1);
    memset(response,' ',8000);
    strcpy(response+8000,"{\"tag_name\" : \"v5.0.1\"}");
    CHECK(ks_release_tag(response,tag) && !wcscmp(tag,L"v5.0.1"));
    CHECK(!ks_release_tag("{\"tag_name\":\"v5.1",tag));
    CHECK(!ks_release_tag("{\"tag_name\":\"v5.1-rc\"}",tag));
    CHECK(!ks_release_tag("{\"tag_name\":\"123456789012345678901234.0\"}",tag));
    srand(314);
    for (int t=0;t<20000;++t) {
        wchar_t src[101];
        int n=rand()%100;
        for(int j=0;j<n;++j) src[j]=L" ها؟میروم،ab_"[rand()%12];
        src[n]=0;
        CHECK(ks_fa_edit(src,buf,512)>=0 && wcslen(buf)<=2*wcslen(src));
        ks_feedback(&a,L"test",src,6);
    }
    puts("V5 policy regressions and 20,000 deterministic cases passed.");
    return 0;
}
