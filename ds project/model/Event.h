#ifndef EVENT_H
#define EVENT_H

                                                                                        
                                                                         
  
                                                                                     
                                                                       
  
                                                                                         
  
                                                                               
                                   
  
                                                                                     
                                                                                         
                                                                                
                                                                                
                                                                                  
                                                                                
                                                                                              
                                                                                           
                                                                                         
                                                                                       
                                                                                
                                                                                
                                                                                
                                                                                              
                                                                                
                                                                                
                                                                                
                                                                                
                                                                                       
                                                                                
                                                                                
  
                                 
                                                                                                
                                                                                    
                                                        
                                                                 
                                                                                               
  
                                                                                      
                                                                                        
                                                                        
                                                                                     
  
                                                                                  
                                                                                     
                                                                
                                                                                        

struct Event
{
                              
    static const int VISIT = 0;
    static const int COMPARE = 1;
    static const int INSERT = 2;
    static const int UNLINK = 3;
    static const int SWAP_VALUE = 4;
    static const int ROTATE = 5;
    static const int UPDATE_HEIGHT = 6;
    static const int UPDATE_SIZE = 7;
    static const int BALANCE_ALERT = 8;
    static const int HIGHLIGHT_SUBTREE = 9;
    static const int HEAP_BUILD = 10;
    static const int HEAP_SWAP = 11;
    static const int HEAPIFY_START = 12;
    static const int HEAPIFY_DONE = 13;
    static const int EXTRACT_MAX = 14;
    static const int MARK_SORTED = 15;
    static const int HEAP_SIZE_CHANGE = 16;
    static const int HEAP_SORT_COMPLETE = 17;
    static const int DONE = 18;
    static const int TYPE_COUNT = 19;

                                            
    static const int ROT_LL = 0;
    static const int ROT_RR = 1;
    static const int ROT_LR = 2;
    static const int ROT_RL = 3;

                                               
    static const int MODE_VISITED = 0;
    static const int MODE_SKIPPED = 1;
    static const int MODE_RESULT = 2;

                                         
    static const int REASON_BUILD = 0;
    static const int REASON_SIFT_UP = 1;
    static const int REASON_SIFT_DOWN = 2;
    static const int REASON_EXTRACT = 3;
    static const int REASON_PLAYER = 4;                                      

                       
    int type;
    int a;
    int b;
    int c;
    int oldVal;
    int newVal;

    Event() : type(DONE), a(0), b(0), c(0), oldVal(0), newVal(0) {}

    Event(int t, int a_, int b_ = 0, int c_ = 0, int oldV = 0, int newV = 0)
        : type(t), a(a_), b(b_), c(c_), oldVal(oldV), newVal(newV) {
    }

                                                      
    bool costsAlarm() const
    {
        return type == VISIT || type == COMPARE;
    }

                                                            
                                                                                      
                                                                        
    Event inverse() const
    {
        Event e = *this;

        if (type == INSERT)
            e.type = UNLINK;
        else if (type == UNLINK)
            e.type = INSERT;
        else if (type != UPDATE_HEIGHT && type != UPDATE_SIZE &&
            type != HEAP_SIZE_CHANGE && type != ROTATE)
            return e;

        e.oldVal = newVal;
        e.newVal = oldVal;
        return e;
    }
};

#endif
