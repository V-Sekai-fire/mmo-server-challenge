// L3: FDB C ABI pairing (CHANGELOG.md, round 1). l3_abi [api]: selects `api` (default: the library's maximum),
// sets, reads back and clears a key. Prints PASS with the version, or the error the library returned.
#define FDB_API_VERSION 740
#include <foundationdb/fdb_c.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void *net(void *a) {
	(void)a;
	fdb_run_network();
	return NULL;
}
static int fail(const char *w, fdb_error_t e) {
	printf("FAIL %s: error %d (%s)\n", w, e, fdb_get_error(e));
	return 1;
}
static fdb_error_t wait(FDBFuture *f) {
	fdb_error_t e = fdb_future_block_until_ready(f);
	return e ? e : fdb_future_get_error(f);
}
int main(int argc, char **argv) {
	int max = fdb_get_max_api_version();
	int api = argc > 1 ? atoi(argv[1]) : max;
	fdb_error_t e = fdb_select_api_version_impl(api, FDB_API_VERSION < api ? api : FDB_API_VERSION);
	if (e) return fail("select_api_version", e);
	if ((e = fdb_setup_network())) return fail("setup_network", e);
	pthread_t th;
	pthread_create(&th, NULL, net, NULL);
	FDBDatabase *db;
	if ((e = fdb_create_database(NULL, &db))) return fail("create_database", e);
	FDBTransaction *tr;
	const uint8_t k[] = "gv/l3/key", v[] = "garrison";
	fdb_database_create_transaction(db, &tr);
	fdb_transaction_set(tr, k, sizeof k - 1, v, sizeof v - 1);
	FDBFuture *f = fdb_transaction_commit(tr);
	if ((e = wait(f))) return fail("commit", e);
	fdb_future_destroy(f);
	fdb_transaction_destroy(tr);
	fdb_database_create_transaction(db, &tr);
	f = fdb_transaction_get(tr, k, sizeof k - 1, 0);
	if ((e = wait(f))) return fail("get", e);
	fdb_bool_t present;
	const uint8_t *out;
	int n;
	fdb_future_get_value(f, &present, &out, &n);
	int same = present && n == (int)sizeof v - 1 && memcmp(out, v, n) == 0;
	fdb_future_destroy(f);
	fdb_transaction_clear(tr, k, sizeof k - 1);
	f = fdb_transaction_commit(tr);
	if ((e = wait(f))) return fail("clear", e);
	fdb_future_destroy(f);
	fdb_transaction_destroy(tr);
	fdb_database_destroy(db);
	fdb_stop_network();
	pthread_join(th, NULL);
	printf("%s api %d (library max %d), read back %s\n", same ? "PASS" : "FAIL", api, max, same ? "equal" : "different");
	return !same;
}
