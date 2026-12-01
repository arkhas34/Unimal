/** \file Unimal names management

   (C) 1999-2006 MacroExpressions.com 

   Version control:
	$Date: 2026/11/27 $
	$Change: 274 $
	$Revision: #25 $
*/

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "uscan.h"
#include "mxmem.h"
#include "unimal.h"
#include "platform.h"


/**************** Simple name hashing algorithm *******************
 ******** (djb2, http://www.cs.yorku.ca/~oz/hash.html ************/
static uint32_t hash(const unsigned char *str)
{
    unsigned long hash = 5381;
    unsigned int c;

    while ( (c = *str++ ) != 0 ) {
        hash = ((hash << 5) + hash) ^ c; /* hash * 33 + c */
    }
    return hash & (UHASHSIZE-1); 
}

/**************** Open hash array ********************/

name_t **uNameList;

/*********** Checking if the name is defined *********/
static name_t *uGetNamePointer(const char *name)
{
	name_t *p;
	if(name==NULL) {
		return NULL;
	}

	p = uNameList[hash((const unsigned char*)name)]; //hash bucket
	for(; p!= NULL && p->name != NULL; p=p->next) { //last entry in the bucket may be half-deleted
		if(strcmp(p->name, name)) {
			//nothing
		}
		else return p;
	}
	return NULL;
}


/*********** Adding an MP value to the hash **************/

/* name management */
#ifdef NAMES_ARE_POOLED 
#ifndef NDEBUG
#   define NAMEPOOLSIZE 8 //to make sure growth occurs
#else
#   define NAMEPOOLSIZE 128
#endif

typedef struct namepool_st namepool_t;
struct namepool_st {
    namepool_t *next;
    name_t name[NAMEPOOLSIZE];
};

typedef struct namepoolstate_st {
    namepool_t *head; //the beginning
    name_t *firstfree; //the first available slot
} namepoolstate_t;

static namepoolstate_t namepoolstate = {NULL, NULL};
#endif //NAMES_ARE_POOLED

//New: combined limit on names of all sorts
static name_t *uNewName(const char *name)
{
    uint32_t i;
    name_t *ret;
#ifdef NAMES_ARE_POOLED
    if(namepoolstate.firstfree == NULL) {
        //need another pool
        namepool_t *p;
        p = mx_malloc(sizeof(*p));
        p->next = namepoolstate.head;
        namepoolstate.head = p;
        
        //FUTURE: handle Undef parsimoniously (doubly-linked list of free?)
        //"format" the pool
        for(i=0; i<NAMEPOOLSIZE-1; i++) {
            p->name[i].next = &p->name[i+1];
            p->name[i].string = NULL;
        }
        p->name[NAMEPOOLSIZE-1].next = NULL;
        p->name[NAMEPOOLSIZE-1].string = NULL;

        namepoolstate.firstfree = &p->name[0];
    }
    ret = namepoolstate.firstfree;
    namepoolstate.firstfree = ret->next;
#else
    ret = mx_malloc(sizeof(*ret));
	ret->string = NULL;
#endif
    //initialize
    i = hash((const unsigned char*)name);
    ret->name = mx_strdup(name);
	ret->next = uNameList[i];
	ret->attrib = 0;
    ret->prev = NULL;

    //register in the hash table
    uNameList[i] = ret;

    return ret;
}

static inline void uRemoveName(name_t *name)
{
	if(name->attrib != 0) {
		return; //has values - cannot remove
	}
	if(name->prev != NULL) {
		return; //was uSave'd - cannot remove
	}
	//TODO: clear the position - or maybe in uUndefine
#ifdef NAMES_ARE_POOLED
	//This is a big TODO to clean names cleanly. For now, simple.
	mx_free((char *)name->name);
	name->name = NULL;
#else //No pooled names

#if 1
	mx_free((char *)name->name);
	if(name->next == NULL) {
		//Do it the hard way via hash
		//- or for now leave it dangling - the first-added name in the bucket
		name->name = NULL;
	}
	else {
		name_t *next = name->next;
		*name = *name->next; //custody Xfer of all members
		mx_free(next);
	}
#else
	{ //This version is way slower but leaves all existing names in place.
		//(Need come back to it if some damn thing uses the pointer instead of the name)
		uint32_t h = hash((const unsigned char*)name->name);
		name_t *q, *p = uNameList[h]; //hash bucket
		
		if(p == name) {
			uNameList[h] = name->next;
		}
		else {
			do {
				q = p;
				p = p->next;
			} while(p!=name); 
			q->next = name->next;
		}
		mx_free((char *)name->name);
		mx_free(name);
	}
#endif
#endif //NAMES_ARE_POOLED
}



//FUTURE: Write name cleanup on exit; for now rely on automatic heap cleanup and file closing on exit

void uSave(const char *name)
{
	name_t *p, *q;
    
    if(mpIsNoExpandSection()) {
        return;
    }

    p = uGetNamePointer(name); //find in a hash bucket
	if(p==NULL) { //not yet allocated
        return;
    }

    q = mx_malloc(sizeof(*q));
    *q = *p;
    if(q->string != NULL) {
        q->string = mx_strdup(q->string); //make a copy of the string independent of p
    }
    p->prev = q;
}

void uRestore(const char *name, unsigned attrib)
{
	name_t *p, *q;
    
    if(mpIsNoExpandSection()) {
        return;
    }

    p = uGetNamePointer(name); //find in a hash bucket
	if(p==NULL) { //not yet allocated
        return;
    }

    q = p->prev;
    if(q==NULL) {
        if((attrib & UATTRIB_USTRING) != 0) {
            if((p->attrib & UATTRIB_USTRING) != 0) {
                mx_free(p->string);
                p->string = NULL;
            }
        }
        p->attrib &= ~attrib;
    }
    else {
        if((attrib & UATTRIB_USTRING) != 0) {
            if((p->attrib & UATTRIB_USTRING) != 0) {
                mx_free(p->string);
            }
            if((q->attrib & UATTRIB_USTRING) == 0) {
                p->string = NULL;
                p->attrib &= ~UATTRIB_USTRING;
            }
            else {
                p->string = q->string;
                p->attrib |= UATTRIB_USTRING;
            }
        }
        else {
            if((q->attrib & UATTRIB_USTRING) != 0) {
                mx_free(q->string);
            }
        }
        if((attrib & UATTRIB_UVAR) != 0) {
            p->attrib = (p->attrib & ~UATTRIB_UVAR) | (q->attrib & UATTRIB_UVAR);
            p->value = q->value;
        }
        if((attrib & UATTRIB_UMACRO) != 0) {
            p->attrib = (p->attrib & ~UATTRIB_UMACRO) | (q->attrib & UATTRIB_UMACRO);
            p->pos = q->pos;
        }
        p->prev = q->prev;
        mx_free(q);
    }
}


/* A replacement with common interface 
With UATTRIB_USTRING or ??UATTRIB_UMACRO pvalue must be custodial!!!
*/
const name_t *uSet(const char *name, void *pvalue, unsigned attrib)
{
	name_t *p;
    
    if(name==NULL || mpIsNoExpandSection()) {
		if(attrib == UATTRIB_USTRING) { //Unsure about UMACRO: for now let it leak a little
			mx_free(pvalue);
		}
		return NULL;
	}

    p = uGetNamePointer(name); //find in a hash bucket
	if(p==NULL) { //not yet allocated
		p = uNewName(name);
	}
	
    //Initialize new location
    switch(attrib) {
    case UATTRIB_UVAR:
        {
            const int32_t *v = pvalue;
	        p->value = *v;
        }
        break;
    case UATTRIB_UMACRO:
        {
            const pos_t *pv = pvalue;
            if((p->attrib & UATTRIB_UMACRO)==0) {
                //the macro not defined yet
	            p->pos = *pv;
	            //already done: p->name = name;
            }
            else {
                //macro already defined! (and this means p was not newly created)
                if(ComparePos(pv, &p->pos)) {
                    //we happen to read the same definition (as in a stupid loop or an unguarded include file
	                return NULL; //indicate that the definition wasn't added
                }
                else {
			        uSetError(UERR_SYNTAX_MREDEF, name);
	                return NULL; //indicate that the definition wasn't added
                }
            }
        }
        break;
    case UATTRIB_USTRING: //this is a new type for Unimal 2.0
        if(p->string != NULL) {
            mx_free(p->string);
        }
        p->string = pvalue;
        break;
    default:
        attrib = 0;
        //FUTURE: set internal error (?) No: uIsDefined needs it to be stored!
        break;
    }

    p->attrib |= attrib;
    return p;
}


void *uGet(const char *name, unsigned attrib)
{
    void *ret = NULL;
	name_t *p = uGetNamePointer(name);
    if(p != NULL) {
        attrib &= p->attrib;
        switch(attrib)
        {
        case UATTRIB_UVAR:
            ret = &p->value;
            break;
        case UATTRIB_UMACRO:
            ret = p;
            break;
        case UATTRIB_USTRING:
            ret = p->string;
            break;
        default:
            //just the existence is asked for; return non-NULL if exists
            if(attrib!=0) {
                ret = p;
            }
            break;
        }
    }
    return ret;
}


int uAssertGetNameValue(const char *name)
{
	int ret;
    const int *pval = uGet(name, UATTRIB_UVAR);
    if(pval == NULL) {
        ret = 0; //default value
		uSetError(UERR_SYNTAX_UNDEFMP, name);
    }
    else {
        ret = *pval;
    }
    return ret;
}

char *uAssertGetNameStr(const char *name)
{
	char *ret;
    char *pval = uGet(name, UATTRIB_USTRING);
    if(pval == NULL) {
        ret = ""; //default value; must not be const *
		uSetError(UERR_SYNTAX_UNDEFMP, name);
    }
    else {
        ret = pval;
    }
    return ret;
}

#if 0 //not used
const void *uAssertGet(const char *name, unsigned attrib)
{
    static const long _default = 0L;
    const void *ret = uGet(name, attrib);
    if(ret == NULL) {
		uSetError(UERR_SYNTAX_UNDEFMP, name);
        ret = &_default; //empty string or 0 value
    }
    return ret;
}
#endif

//--------------------------------------------------



/********************** Defined/Undefine **********************/

//Allows to undefine what's not been defined, too.
//Also, multiple bits can be set in attrib
void uUndefine(const char *name, unsigned attrib)
{
    name_t *p;
    assert(!mpIsNoExpandSection());
	p = uGetNamePointer(name);
    if(p!=NULL) {
        if((p->attrib & attrib & UATTRIB_USTRING) != 0) {
            if(p->string != NULL) { //this test should be redundant
                mx_free(p->string);
                p->string = NULL;
            }
        }
        if((p->attrib & attrib & UATTRIB_UMACRO) != 0) {
            assert(p->pos.finfo->count > 0);
            p->pos.finfo->count--; //decrement use count
        }
        p->attrib &= ~attrib;
		uRemoveName(p);
    }
}

//Returns non-zero if at least one inquired attrib is defined
int uIsDefined(const char *name, unsigned attrib)
{
	name_t *p = uGetNamePointer(name);
    if(p==NULL) {
        return 0;
    }
    return p->attrib & attrib;
}


