#include "displaytext.h"

DISPLAYTEXT *DISPLAYTEXT_CREATE(char *title)
{
  DISPLAYTEXT *v = malloc(sizeof(DISPLAYTEXT));
  if(!v)
  {
    return NULL;
  }
  memset(v, 0, sizeof(DISPLAYTEXT));
  
  return v;
}

void DISPLAYTEXT_DESTROY(DISPLAYTEXT *v)
{
  if(!v)
  {
    return;
  }

  free(v);
}

int DISPLAYTEXT_SHOULDCLOSE(DISPLAYTEXT *v)
{
  return FALSE;
}

void DISPLAYTEXT_BEGIN(DISPLAYTEXT *v)
{ 
}

void DISPLAYTEXT_END(DISPLAYTEXT *v)
{
}

int DISPLAYTEXT_WIDTH(DISPLAYTEXT *v)
{ 
}

int DISPLAYTEXT_HEIGHT(DISPLAYTEXT *v)
{
}

void DISPLAYTEXT_BEGIN3D(DISPLAYTEXT *v)
{ 
}

void DISPLAYTEXT_END3D(DISPLAYTEXT *v)
{ 
}

