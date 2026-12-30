	.set noreorder
#include "pspimport.s"
/* dipanggil aplikasi; lemah karena modulnya baru dimuat belakangan */
	IMPORT_START	"SiniarNote",0x40090000
	IMPORT_FUNC	"SiniarNote",0x35F80462,snNote
