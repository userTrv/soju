/* Криптография движка (GnuTLS): эллиптические кривые в bcrypt, корневые сертификаты ECDSA в
   crypt32 и schannel. С аргументом HOST ещё и HTTPS-запрос к нему через WinHTTP. */
#include <windows.h>
#include <wincrypt.h>
#include <bcrypt.h>
#include <winhttp.h>
#define SECURITY_WIN32
#include <security.h>
#include <schannel.h>
#include <stdio.h>

static int ecdsa(void) {
  BCRYPT_ALG_HANDLE alg;
  BCRYPT_KEY_HANDLE key = NULL;
  UCHAR hash[48] = {1}, sig[96];
  ULONG n = 0;
  return !BCryptOpenAlgorithmProvider(&alg, BCRYPT_ECDSA_P384_ALGORITHM, NULL, 0) &&
         !BCryptGenerateKeyPair(alg, &key, 384, 0) && !BCryptFinalizeKeyPair(key, 0) &&
         !BCryptSignHash(key, NULL, hash, sizeof hash, sig, sizeof sig, &n, 0) &&
         !BCryptVerifySignature(key, NULL, hash, sizeof hash, sig, n, 0);
}

static int ecc_roots(void) {
  HCERTSTORE store = CertOpenSystemStoreA(0, "ROOT");
  PCCERT_CONTEXT c = NULL;
  int n = 0;
  while ((c = CertEnumCertificatesInStore(store, c)))
    n += !strcmp(c->pCertInfo->SubjectPublicKeyInfo.Algorithm.pszObjId, szOID_ECC_PUBLIC_KEY);
  CertCloseStore(store, 0);
  return n > 0;
}

static int schannel(void) {
  CredHandle cred;
  TimeStamp t;
  char name[] = "Microsoft Unified Security Protocol Provider";
  return AcquireCredentialsHandleA(NULL, name, SECPKG_CRED_OUTBOUND, NULL, NULL, NULL, NULL, &cred, &t) == SEC_E_OK;
}

static DWORD https(const char *host) {
  wchar_t w[256];
  DWORD code = 0, size = sizeof code;
  MultiByteToWideChar(CP_UTF8, 0, host, -1, w, 256);
  HINTERNET s = WinHttpOpen(L"soju-test", WINHTTP_ACCESS_TYPE_NO_PROXY, NULL, NULL, 0);
  HINTERNET c = WinHttpConnect(s, w, 443, 0);
  HINTERNET r = WinHttpOpenRequest(c, L"GET", L"/", NULL, NULL, NULL, WINHTTP_FLAG_SECURE);
  if (!WinHttpSendRequest(r, NULL, 0, NULL, 0, 0, 0) || !WinHttpReceiveResponse(r, NULL)) return GetLastError();
  WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, NULL, &code, &size, NULL);
  return code;
}

int main(int argc, char **argv) {
  if (argc > 1) printf("%s %lu\n", argv[1], https(argv[1]));
  else printf("ecdsa=%d ecc_roots=%d schannel=%d\n", ecdsa(), ecc_roots(), schannel());
  return 0;
}
