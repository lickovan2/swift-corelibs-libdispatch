#include <dispatch/dispatch.h>
#include <windows.h>
#include <stdio.h>
static double busy(void) { FILETIME a, b, k, u; GetProcessTimes(GetCurrentProcess(), &a, &b, &k, &u); return ((((ULONGLONG)k.dwHighDateTime << 32) | k.dwLowDateTime) + (((ULONGLONG)u.dwHighDateTime << 32) | u.dwLowDateTime)) / 1e7; }
int main(void) {
	HANDLE r, w; LARGE_INTEGER f; QueryPerformanceFrequency(&f);
	CreatePipe(&r, &w, NULL, 65536);
	__block LARGE_INTEGER got; dispatch_semaphore_t sema = dispatch_semaphore_create(0);
	dispatch_io_t io = dispatch_io_create(DISPATCH_IO_STREAM, (dispatch_fd_t)r, dispatch_get_global_queue(0, 0), ^(int e) { (void)e; });
	dispatch_io_set_low_water(io, 1);
	dispatch_io_read(io, 0, SIZE_MAX, dispatch_get_global_queue(0, 0), ^(bool done, dispatch_data_t data, int e) { (void)done; (void)e; if (data && dispatch_data_get_size(data)) { QueryPerformanceCounter(&got); dispatch_semaphore_signal(sema); } });
	Sleep(500); double before = busy(); Sleep(10000);
	printf("idle for 10 s: %.2f s of processor time\n", busy() - before);
	double sum = 0, worst = 0; 
	for (int i = 0; i < 300; i++) { LARGE_INTEGER s; DWORD n; Sleep(20); QueryPerformanceCounter(&s); WriteFile(w, "x", 1, &n, NULL); dispatch_semaphore_wait(sema, DISPATCH_TIME_FOREVER); double ms = (got.QuadPart - s.QuadPart) * 1000.0 / f.QuadPart; sum += ms; if (ms > worst) worst = ms; }
	printf("a byte after 20 ms of silence arrives after %.3f ms, worst %.3f ms\n", sum / 300, worst);
	return 0;
}
