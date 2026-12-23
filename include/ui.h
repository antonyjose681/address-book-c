#ifndef UI_H
#define UI_H

#include "address_book.h"

/* Runs the main interactive Address Book menu loop until exit or EOF. */
void ui_run(AddressBook *book);

/* Individual feature flows exposed for modular structure. */
void ui_add_contact(AddressBook *book);
void ui_search_contacts(const AddressBook *book);
void ui_edit_contact(AddressBook *book);
void ui_delete_contact(AddressBook *book);
void ui_list_contacts(const AddressBook *book);
void ui_save_contacts(AddressBook *book);
void ui_sort_contacts(AddressBook *book);

#endif /* UI_H */
