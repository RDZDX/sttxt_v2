#include "Sttxt_v2.h"

vm_sms_msg_data_t *message_data = NULL;
VMWCHAR f_wname[100] = {0};
VMFILE f_write;
VMUINT nwrite;
VMBOOL trigeris1 = VM_FALSE;
VMBOOL trigeris2 = VM_FALSE;
static VMINT16 *sms_ids = NULL;
static VMINT sms_total = 0;
static VMINT sms_pos = 0;
static VMBOOL sms_reading = VM_FALSE;

static void mre_read_next_sms(void);
static void mre_finish_sms_read(void);
static VMBOOL save_to_main_file = VM_FALSE;

void vm_main(void)
{

    vm_reg_sysevt_callback(handle_sysevt);
    checkFileExist();

}

void handle_sysevt(VMINT message, VMINT param)
{

    switch (message) {
        case VM_MSG_CREATE:
            break;
        case VM_MSG_PAINT:
            if (trigeris2 == VM_FALSE) {vm_pmng_set_bg();}
            trigeris2 = VM_TRUE;
            break;
	case VM_MSG_HIDE:
            break;
        case VM_MSG_QUIT:
            break;
    }
}

void mre_read_sms(void)
{
    VMINT i;

    if (sms_reading) {
        return;
    }

    sms_total = vm_sms_get_box_size(VM_SMS_BOX_INBOX);
    if (sms_total <= 0) {
        return;
    }

    sms_ids = (VMINT16 *)vm_malloc(sizeof(VMINT16) * sms_total);
    message_data = (vm_sms_msg_data_t *)vm_malloc(sizeof(vm_sms_msg_data_t));

    if (sms_ids == NULL || message_data == NULL) {
        mre_finish_sms_read();
        return;
    }

    memset(message_data, 0, sizeof(vm_sms_msg_data_t));

    message_data->content_buff = (VMINT8 *)vm_malloc((500 + 1) * 2);
    if (message_data->content_buff == NULL) {
        mre_finish_sms_read();
        return;
    }

    message_data->content_buff_size = 500 * 2;
    memset(message_data->content_buff, 0, (500 + 1) * 2);

    /* Save the IDs first so inbox changes don't shift the indexes mid-read. */
    for (i = 0; i < sms_total; ++i) {
        sms_ids[i] = vm_sms_get_msg_id(VM_SMS_BOX_INBOX, i);
    }

    sms_pos = 0;
    sms_reading = VM_TRUE;
    mre_read_next_sms();
}

static void mre_read_next_sms(void)
{
    if (sms_pos >= sms_total) {
        mre_finish_sms_read();
        vm_create_timer_ex(500, timer);  /* Exit after all reads finish. */
        return;
    }

    memset(message_data->content_buff, 0, (500 + 1) * 2);

    vm_sms_read_msg(sms_ids[sms_pos], 0, message_data, mre_sms_read_callback_function, NULL);
}

static void mre_sms_read_callback_function(vm_sms_callback_t *callback_data)
{
    if (callback_data == NULL) {
        mre_finish_sms_read();
        return;
    }

    if (callback_data->result == 1 && callback_data->cause == VM_SMS_CAUSE_NO_ERROR) {

        if (callback_data->action != VM_SMS_ACTION_READ) {
            /* Ignore non-final callbacks, if the SDK sends them. */
            return;
        }

        mre_msg_content_display();
    }

    /* Continue even if this particular message could not be read. */
    ++sms_pos;
    mre_read_next_sms();
}

static void mre_msg_content_display(void)
{
    VMCHAR ascii_data[2001] = {0};
    VMWCHAR individual_name[100];
    VMWCHAR individual_path[100];
    VMWCHAR *output_path;
    VMINT open_mode;

    if (message_data == NULL || message_data->content_buff == NULL) {
        return;
    }

    vm_chset_convert(VM_CHSET_UTF16LE, VM_CHSET_UTF8, (VMSTR)message_data->content_buff, ascii_data, sizeof(ascii_data));
    ascii_data[sizeof(ascii_data) - 1] = '\0';

    if (save_to_main_file == VM_TRUE) {
        output_path = f_wname;
        open_mode = MODE_APPEND;
    } else {
        create_auto_filename(individual_name, "txt");
        create_auto_full_path_name(individual_path, individual_name);
        output_path = individual_path;
        open_mode = MODE_CREATE_ALWAYS_WRITE;
    }

    f_write = vm_file_open(output_path, open_mode, FALSE);
    if (f_write >= 0) {
        vm_file_write(f_write, ascii_data, strlen(ascii_data), &nwrite);
        vm_file_write(f_write, "\r\n", 2, &nwrite);
        vm_file_close(f_write);
    }
}

void create_auto_full_path_name(VMWSTR result, VMWSTR fname)
{

    VMINT drv;
    VMCHAR fAutoFileName[100];
    VMWCHAR wAutoFileName[100];

    if ((drv = vm_get_removable_driver()) < 0) {
       drv = vm_get_system_driver();
    }

    sprintf(fAutoFileName, "%c:\\", drv);
    vm_ascii_to_ucs2(wAutoFileName, (strlen(fAutoFileName) + 1) * 2, fAutoFileName);
    vm_wstrcat(wAutoFileName, fname);
    vm_wstrcpy(result, wAutoFileName);

}

void checkFileExist(void)
{
    VMWCHAR appName[100];

    create_app_txt_filename(appName, "txt");
    create_auto_full_path_name(f_wname, appName);

    save_to_main_file = (vm_file_get_attributes(f_wname) != -1) ? VM_TRUE : VM_FALSE;

    mre_read_sms();
}

void timer(int a)
{
     vm_delete_timer_ex(a);
     //vm_vibrator_once();
     vm_exit_app();
}

void create_auto_filename(VMWSTR text, VMSTR extt)
{
    struct vm_time_t curr_time;
    VMCHAR fAutoFileName[100];
    int rand1 = rand() % 99;

    vm_get_time(&curr_time);
    sprintf(fAutoFileName, "%02d%02d%02d%02d%02d.%s", curr_time.mon, curr_time.day, curr_time.hour, rand1, curr_time.sec, extt);
    vm_ascii_to_ucs2(text, (strlen(fAutoFileName) + 1) * 2, fAutoFileName);

}

void create_app_txt_filename(VMWSTR text, VMSTR extt)
{
    VMWCHAR fullPath[100];
    VMWCHAR appName[100];
    VMWCHAR wfile_extension[8];

    vm_get_exec_filename(fullPath);
    vm_get_filename(fullPath, appName);
    vm_ascii_to_ucs2(wfile_extension, 8, extt);
    vm_wstrncpy(text, appName, vm_wstrlen(appName) - 3);
    vm_wstrcat(text, wfile_extension);

}

static void mre_finish_sms_read(void)
{
    if (message_data != NULL) {
        if (message_data->content_buff != NULL) {
            vm_free(message_data->content_buff);
            message_data->content_buff = NULL;
        }

        vm_free(message_data);
        message_data = NULL;
    }

    if (sms_ids != NULL) {
        vm_free(sms_ids);
        sms_ids = NULL;
    }

    sms_total = 0;
    sms_pos = 0;
    sms_reading = VM_FALSE;
}
