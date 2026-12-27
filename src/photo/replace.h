#pragma once
// Only the archive worker accesses these buffers. Keep one predecessor per car.
static int commit_copy(void);
static struct vehicle_copy prior_copy;
static int prior_matches(const char *path){
    struct stat st;
    return !lstat(path,&st) && S_ISREG(st.st_mode) && read_copy(path,&prior_copy)
        && !memcmp(prior_copy.digest,prior_digest,sizeof prior_digest);
}
static int same_album(void){
    return valid() && snapshot(&job)==1 && job.flags==selected && job.size==count &&
        count && job.codes[0]==saved.id && !memcmp(job.codes,album,count*sizeof *album);
}
static const char *replace_verified(void){
    char path[256],backup[264],stage[264];
    if(!fresh_save || !same_album())return "Photo unverified";
    if(!paths(path,NULL) || !prior_matches(path))return "Previous photo changed";
    snprintf(backup,sizeof backup,"%s.bak",path);
    snprintf(stage,sizeof stage,"%s.bak.tmp",path);
    FILE *f=fopen(stage,"wb");
    if(!f)return "Backup unavailable";
    int ok=fwrite(&prior_copy,1,archive_bytes(&prior_copy),f)==archive_bytes(&prior_copy) && !fflush(f) && !fsync(fileno(f));
    if(fclose(f) || !ok || !read_copy(stage,&checkfile) ||
       !same_copy(&prior_copy,&checkfile) || !valid() || rename(stage,backup)){
        unlink(stage);
        return "Backup unverified";
    }
    if(!read_copy(backup,&checkfile) || !same_copy(&prior_copy,&checkfile) ||
       !same_album() || !commit_copy())return "Replacement interrupted";
#ifdef PHOTO_TEST
    archive_test_after_commit(path);
#endif
    if(!read_copy(path,&checkfile) || !same_copy(&saved,&checkfile) || !same_album()){
        if(!prior_matches(backup) || rename(backup,path) || !prior_matches(path))
            return "Check photo backup";
        return "Previous photo restored";
    }
    verified_shot=1;
    return NULL;
}
