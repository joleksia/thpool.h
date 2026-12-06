# ========

MK_ROOT	= $(dir $(realpath $(firstword $(MAKEFILE_LIST))))
MK_NAME = thpool

# ========

.PHONY : install

install :
	mkdir -p /usr/local/include/$(MK_NAME)/
	cp -f $(MK_NAME).h /usr/local/include/$(MK_NAME)/
	ln -nfs /usr/local/include/$(MK_NAME)/$(MK_NAME).h /usr/local/include/$(MK_NAME).h

.PHONY : remove

remove :
	rm -rf /usr/local/include/$(MK_NAME)
	rm -f /usr/local/include/$(MK_NAME).h

# ========
