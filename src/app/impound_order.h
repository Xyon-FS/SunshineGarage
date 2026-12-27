#pragma once

// Worker only. Compare property positions within one collection, never
// between garage and impound. capture_groups already verified both roots.
static int read_collections396(struct request *r,uint32_t inv){
    if(r->truncated){r->why="Incomplete group";return 0;}
    if(pending.count && !read_children(r,inv))return 0;
    if(pending.impounded<2)return 1;

    const struct record *root=NULL;
    for(int n=0;n<pending.impounded;n++){
        int k=pending.impound[n];
        const struct link_row *prop=&chain[2][r->next[k].rank[2]-1];
        if(!n){
            for(unsigned j=0;j<r->rows[3].count;j++){
                const struct record *x=&r->rows[3].records[j];
                if(!memcmp(x->id,prop->parent,16)){root=x;break;}
            }
        }
        if(!root || root->item!=0xf773fc77u || memcmp(root->id,prop->parent,16) ||
           !root->meta[8] || root->meta[8]>48){
            pending.impound_manual=1;
            phone_log("MG396 impound unavailable: no common root");
            return 1;
        }
        // Several cars can share a depot. Its child position alone cannot
        // establish which bay comes first in the native list.
        for(int j=0;j<n;j++){
            int other=pending.impound[j];
            if(r->next[other].rank[2]==r->next[k].rank[2]){
                pending.impound_manual=1;
                phone_log("MG396 impound unavailable: shared depot");
                return 1;
            }
        }
    }

    // Reuse the verified child reader and its cancellation path. Keep the
    // published summary untouched and never cache the impound positions.
    static __typeof__(pending) garage;
    garage=pending;
    unsigned reads=r->last_reads309;
    pending.count=pending.linked=garage.impounded;
    pending.groups=1;
    memcpy(pending.root[0],root->id,16);
    pending.children[0]=root->meta[8];
    memcpy(pending.index,garage.impound,garage.impounded*sizeof(int));
    memset(pending.position,0,sizeof pending.position);
    int hints=loaded312;
    loaded312=0;  // A garage hint cannot certify depot order.
    int ok=read_children(r,inv);
    loaded312=hints;
    if(!ok)cancel_index322(r);
    if(ok){
        for(int i=0;i<pending.count;i++){
            int rank=0;
            for(int j=0;j<pending.count;j++)
                rank+=pending.position[j]<pending.position[i];
            garage.impound[rank]=pending.index[i];
        }
        phone_log("MG396 impound ordered=%d reads=%u",pending.count,r->last_reads309);
    }
    pending=garage;
    r->last_reads309=reads;
    return ok;
}
